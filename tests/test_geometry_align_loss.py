"""CPU unit tests for local-part GIoU and focal point-to-surface alignment losses."""

import csv
import importlib.util
import json
from pathlib import Path
import sys
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import patch

import numpy as np
import torch
import torch.nn as nn

SCRIPTS = Path(__file__).resolve().parents[1] / "scripts"
sys.path.insert(0, str(SCRIPTS))
import geometry_align_loss as gal  # noqa: E402
from test_canonical_pipeline import regression  # noqa: E402

spec = importlib.util.spec_from_file_location("train_ptv3_reg_geom_test", SCRIPTS / "train_ptv3_reg.py")
train_runner = importlib.util.module_from_spec(spec)
spec.loader.exec_module(train_runner)
sys.path.pop(0)


def _sample_recessed_surface_points(L=20.0, W=12.0, H=8.0, h_in=3.0,
                                    sx=0.2, ex=0.35, sy=0.2, ey=0.3, n_grid=8):
    x1, x2 = L * sx, L * (1.0 - ex)
    y1, y2 = W * sy, W * (1.0 - ey)
    zf = H - h_in
    pts = []
    # Outer 4 walls (z in [0, H])
    for t in np.linspace(0.0, 1.0, n_grid):
        for z in np.linspace(0.0, H, n_grid):
            pts.extend([
                [t * L, 0.0, z],
                [t * L, W, z],
                [0.0, t * W, z],
                [L, t * W, z],
            ])
    # Recess floor
    for x in np.linspace(x1, x2, n_grid):
        for y in np.linspace(y1, y2, n_grid):
            pts.append([x, y, zf])
    # Recess 4 inner walls
    for z in np.linspace(zf, H, n_grid):
        for x in np.linspace(x1, x2, n_grid):
            pts.append([x, y1, z])
            pts.append([x, y2, z])
        for y in np.linspace(y1, y2, n_grid):
            pts.append([x1, y, z])
            pts.append([x2, y, z])
    # Top rim corners
    for x in (0.0, L):
        for y in (0.0, W):
            pts.append([x, y, H])
    return np.asarray(pts, dtype=np.float32)


def _sample_lhouse_surface_points(L=20.0, W=14.0, H=6.0, rl=0.4, rw=0.5, n_grid=8):
    xc, yc = L * (1.0 - rl), W * (1.0 - rw)
    pts = []
    for z in np.linspace(0.0, H, n_grid):
        for x in np.linspace(0.0, L, n_grid):
            pts.append([x, 0.0, z])
        for y in np.linspace(0.0, W, n_grid):
            pts.append([0.0, y, z])
        for x in np.linspace(0.0, xc, n_grid):
            pts.append([x, W, z])
        for y in np.linspace(0.0, yc, n_grid):
            pts.append([L, y, z])
        for y in np.linspace(yc, W, n_grid):
            pts.append([xc, y, z])
        for x in np.linspace(xc, L, n_grid):
            pts.append([x, yc, z])
    # Roof
    for x in np.linspace(0.0, xc, n_grid):
        for y in np.linspace(0.0, W, n_grid):
            pts.append([x, y, H])
    for x in np.linspace(xc, L, n_grid):
        for y in np.linspace(0.0, yc, n_grid):
            pts.append([x, y, H])
    return np.asarray(pts, dtype=np.float32)


def _sample_flattop_hip_points(L=16.0, W=12.0, H=8.0, rL=0.5, rW=0.4, wr=0.6, n_grid=8):
    Hw = H * wr
    x1, x2 = 0.5 * L * (1.0 - rL), 0.5 * L * (1.0 + rL)
    y1, y2 = 0.5 * W * (1.0 - rW), 0.5 * W * (1.0 + rW)
    pts = []
    for t in np.linspace(0.0, 1.0, n_grid):
        for z in np.linspace(0.0, Hw, n_grid):
            pts.extend([[t * L, 0.0, z], [t * L, W, z], [0.0, t * W, z], [L, t * W, z]])
        for s in np.linspace(0.0, 1.0, n_grid):
            # Front/back hip trapezoids
            pts.append([t * L + s * (x1 + t * (x2 - x1) - t * L), s * y1, Hw + s * (H - Hw)])
            pts.append([t * L + s * (x1 + t * (x2 - x1) - t * L), W - s * (W - y2), Hw + s * (H - Hw)])
            # Left/right hip trapezoids
            pts.append([s * x1, t * W + s * (y1 + t * (y2 - y1) - t * W), Hw + s * (H - Hw)])
            pts.append([L - s * (L - x2), t * W + s * (y1 + t * (y2 - y1) - t * W), Hw + s * (H - Hw)])
    for x in np.linspace(x1, x2, n_grid):
        for y in np.linspace(y1, y2, n_grid):
            pts.append([x, y, H])
    return np.asarray(pts, dtype=np.float32)


def _sample_gable_points(L=14.0, W=10.0, H=8.0, wr=0.5, rr=0.35, n_grid=8):
    Hw = H * wr
    ry = W * rr
    pts = []
    for x in np.linspace(0.0, L, n_grid):
        for z in np.linspace(0.0, Hw, n_grid):
            pts.extend([[x, 0.0, z], [x, W, z]])
        for s in np.linspace(0.0, 1.0, n_grid):
            pts.append([x, s * ry, Hw + s * (H - Hw)])
            pts.append([x, ry + s * (W - ry), H - s * (H - Hw)])
    for y in np.linspace(0.0, W, n_grid):
        z_top = Hw + (y / max(ry, 1e-6)) * (H - Hw) if y <= ry else Hw + ((W - y) / max(W - ry, 1e-6)) * (H - Hw)
        for z in np.linspace(0.0, z_top, n_grid):
            pts.extend([[0.0, y, z], [L, y, z]])
    return np.asarray(pts, dtype=np.float32)


class _TinyDummyNet(nn.Module):
    def __init__(self, out_dim):
        super().__init__()
        self.net = nn.Sequential(nn.Linear(3, 16), nn.ReLU(), nn.Linear(16, out_dim))

    def forward(self, points, aux):
        feat = points[:, :, :3].mean(dim=1)
        return self.net(feat)


class GeometryAlignLossTests(unittest.TestCase):
    def test_zero_loss_at_exact_ground_truth_for_all_supported_classes(self):
        cases = [
            (
                "RecessedRoofHouse",
                list(gal._REQUIRED_PART_TARGETS["RecessedRoofHouse"]),
                [20.0, 12.0, 8.0, 3.0, 0.2, 0.35, 0.2, 0.3],
                _sample_recessed_surface_points(),
            ),
            (
                "LShapedHouse",
                list(gal._REQUIRED_PART_TARGETS["LShapedHouse"]),
                [20.0, 14.0, 0.4, 0.5, 6.0],
                _sample_lhouse_surface_points(),
            ),
            (
                "FlatTopHipRoofHouse",
                list(gal._REQUIRED_PART_TARGETS["FlatTopHipRoofHouse"]),
                [16.0, 12.0, 0.5, 0.4, 8.0, 0.6],
                _sample_flattop_hip_points(),
            ),
            (
                "GableRoofHouse",
                list(gal._REQUIRED_PART_TARGETS["GableRoofHouse"]),
                [14.0, 10.0, 8.0, 0.5, 0.35],
                _sample_gable_points(),
            ),
            (
                "ShortRidgeHipRoofHouse",
                list(gal._REQUIRED_PART_TARGETS["ShortRidgeHipRoofHouse"]),
                [14.0, 10.0, 8.0, 0.5, 6.0, 0.35],
                None,
            ),
        ]
        for class_name, targets, vals, cloud in cases:
            with self.subTest(class_name=class_name):
                true_t = torch.tensor([vals], dtype=torch.float32)
                pred_t = true_t.clone()
                pa = gal.part_alignment_loss(pred_t, true_t, class_name, targets)
                self.assertAlmostEqual(float(pa.item()), 0.0, places=5)
                if cloud is not None:
                    centered = (cloud - cloud.mean(axis=0)) / max(np.linalg.norm(cloud - cloud.mean(axis=0), axis=1).max(), 1e-6)
                    pts_t = torch.from_numpy(centered).unsqueeze(0)
                    sa = gal.point_surface_alignment_loss(pts_t, pred_t, true_t, class_name, targets)
                    self.assertLess(float(sa.item()), 1e-3)

    def test_misalignment_increases_both_losses(self):
        # 1) RecessedRoofHouse: shift recess margins and depth
        rec_targets = list(gal._REQUIRED_PART_TARGETS["RecessedRoofHouse"])
        rec_true = torch.tensor([[20.0, 12.0, 8.0, 3.0, 0.2, 0.35, 0.2, 0.3]], dtype=torch.float32)
        rec_small_err = torch.tensor([[20.0, 12.0, 8.0, 2.5, 0.23, 0.32, 0.22, 0.28]], dtype=torch.float32)
        rec_large_err = torch.tensor([[20.0, 12.0, 8.0, 1.0, 0.45, 0.10, 0.40, 0.10]], dtype=torch.float32)
        cloud = _sample_recessed_surface_points()
        pts_rec = torch.from_numpy((cloud - cloud.mean(0)) / 12.0).unsqueeze(0)
        self.assertLess(
            float(gal.part_alignment_loss(rec_small_err, rec_true, "RecessedRoofHouse", rec_targets)),
            float(gal.part_alignment_loss(rec_large_err, rec_true, "RecessedRoofHouse", rec_targets)),
        )
        self.assertLess(
            float(gal.point_surface_alignment_loss(pts_rec, rec_small_err, rec_true, "RecessedRoofHouse", rec_targets)),
            float(gal.point_surface_alignment_loss(pts_rec, rec_large_err, rec_true, "RecessedRoofHouse", rec_targets)),
        )

        # 2) LShapedHouse: shift corner + verify cutout intrusion into real solid points
        l_targets = list(gal._REQUIRED_PART_TARGETS["LShapedHouse"])
        l_true = torch.tensor([[20.0, 14.0, 0.4, 0.5, 6.0]], dtype=torch.float32)
        l_shifted = torch.tensor([[20.0, 14.0, 0.75, 0.75, 6.0]], dtype=torch.float32)  # huge cutout intruding into solid wing
        l_cloud = _sample_lhouse_surface_points()
        pts_l = torch.from_numpy((l_cloud - l_cloud.mean(0)) / 12.0).unsqueeze(0)
        self.assertGreater(
            float(gal.part_alignment_loss(l_shifted, l_true, "LShapedHouse", l_targets)),
            0.35,
        )
        self.assertGreater(
            float(gal.point_surface_alignment_loss(pts_l, l_shifted, l_true, "LShapedHouse", l_targets)),
            float(gal.point_surface_alignment_loss(pts_l, l_true, l_true, "LShapedHouse", l_targets)) + 0.05,
        )

    def test_invalid_inverted_boxes_remain_finite_with_restoring_gradients(self):
        # Inverted recess margins (s_x + e_x = 1.2 > 1.0)
        rec_targets = list(gal._REQUIRED_PART_TARGETS["RecessedRoofHouse"])
        rec_true = torch.tensor([[20.0, 12.0, 8.0, 3.0, 0.2, 0.35, 0.2, 0.3]], dtype=torch.float32)
        rec_bad = torch.tensor([[20.0, 12.0, 8.0, -1.0, 0.7, 0.5, 0.6, 0.6]], dtype=torch.float32, requires_grad=True)
        loss = gal.part_alignment_loss(rec_bad, rec_true, "RecessedRoofHouse", rec_targets)
        self.assertTrue(torch.isfinite(loss))
        loss.backward()
        self.assertTrue(torch.isfinite(rec_bad.grad).all())
        # Restoring gradient must push s_x/e_x down (>0) and innerHeight up (<0).
        self.assertGreater(float(rec_bad.grad[0, 4]), 0.0)
        self.assertGreater(float(rec_bad.grad[0, 5]), 0.0)
        self.assertLess(float(rec_bad.grad[0, 3]), 0.0)

        # Out-of-bounds L-house ratios
        l_targets = list(gal._REQUIRED_PART_TARGETS["LShapedHouse"])
        l_true = torch.tensor([[20.0, 14.0, 0.4, 0.5, 6.0]], dtype=torch.float32)
        l_bad = torch.tensor([[20.0, 14.0, 1.2, -0.2, 6.0]], dtype=torch.float32, requires_grad=True)
        l_loss = gal.part_alignment_loss(l_bad, l_true, "LShapedHouse", l_targets)
        self.assertTrue(torch.isfinite(l_loss))
        l_loss.backward()
        self.assertTrue(torch.isfinite(l_bad.grad).all())

    def test_autograd_matches_finite_differences(self):
        eps = 1e-3
        # RecessedRoofHouse
        rec_targets = list(gal._REQUIRED_PART_TARGETS["RecessedRoofHouse"])
        rec_true = torch.tensor([[20.0, 12.0, 8.0, 3.0, 0.2, 0.35, 0.2, 0.3]], dtype=torch.float32)
        rec_pred_vals = [19.4, 12.4, 8.3, 2.4, 0.26, 0.29, 0.24, 0.25]
        cloud_rec = _sample_recessed_surface_points()
        pts_rec = torch.from_numpy((cloud_rec - cloud_rec.mean(0)) / 12.0).unsqueeze(0)

        for fn in (
            lambda p: gal.part_alignment_loss(p, rec_true, "RecessedRoofHouse", rec_targets),
            lambda p: gal.point_surface_alignment_loss(pts_rec, p, rec_true, "RecessedRoofHouse", rec_targets),
        ):
            p = torch.tensor([rec_pred_vals], dtype=torch.float32, requires_grad=True)
            val = fn(p)
            val.backward()
            grad = p.grad.detach()[0]
            self.assertTrue(torch.isfinite(grad).all())
            for k in range(len(rec_pred_vals)):
                p_plus = torch.tensor([rec_pred_vals], dtype=torch.float32)
                p_minus = torch.tensor([rec_pred_vals], dtype=torch.float32)
                p_plus[0, k] += eps
                p_minus[0, k] -= eps
                fd = float((fn(p_plus) - fn(p_minus)) / (2.0 * eps))
                self.assertAlmostEqual(float(grad[k]), fd, delta=max(0.05, 0.08 * abs(fd)))

        # LShapedHouse
        l_targets = list(gal._REQUIRED_PART_TARGETS["LShapedHouse"])
        l_true = torch.tensor([[20.0, 14.0, 0.4, 0.5, 6.0]], dtype=torch.float32)
        l_pred_vals = [19.5, 14.3, 0.52, 0.38, 6.2]
        cloud_l = _sample_lhouse_surface_points()
        pts_l = torch.from_numpy((cloud_l - cloud_l.mean(0)) / 12.0).unsqueeze(0)
        for fn in (
            lambda p: gal.part_alignment_loss(p, l_true, "LShapedHouse", l_targets),
            lambda p: gal.point_surface_alignment_loss(pts_l, p, l_true, "LShapedHouse", l_targets),
        ):
            p = torch.tensor([l_pred_vals], dtype=torch.float32, requires_grad=True)
            val = fn(p)
            val.backward()
            grad = p.grad.detach()[0]
            self.assertTrue(torch.isfinite(grad).all())
            for k in range(len(l_pred_vals)):
                p_plus = torch.tensor([l_pred_vals], dtype=torch.float32)
                p_minus = torch.tensor([l_pred_vals], dtype=torch.float32)
                p_plus[0, k] += eps
                p_minus[0, k] -= eps
                fd = float((fn(p_plus) - fn(p_minus)) / (2.0 * eps))
                self.assertAlmostEqual(float(grad[k]), fd, delta=max(0.05, 0.08 * abs(fd)))

    def test_train_ptv3_reg_command_routing_for_alignment_losses(self):
        args = SimpleNamespace(
            data_root="data", log_root="logs", run_tag="v16_test", batch_size=4, epochs=10,
            seed=42, num_workers=0, normal_workers=0, normal_backend="numpy", normal_threads=4,
            cache_points=True, grid_size=0.02, patch_size=128, ptv3_repo=None, flash=False,
            canonical_align=True, lhouse_canonical=True, lhouse_robust_bbox=False,
            lhouse_corner_loss_weight=0.0, tower_profile_loss_weight=0.0, tower_clear_height=False,
            spatial_pyramid=True, coupled_geom_loss_weight=0.2, net_canonical_align=False,
            bbox_residual_physical_aux=True, wall_dropout_prob=0.18,
            indented_symmetry_180=False, asym_ridge_symmetry_180=False,
            gabled_ridge_symmetry_180=False, truncated_scale_balanced=True,
            part_align_loss_weight=0.4, surface_align_loss_weight=0.3,
        )
        by_name = {r[0]: train_runner.commands(args, r)[1] for r in train_runner.RECIPES}
        self.assertIn("--part_align_loss_weight", by_name["RecessedRoofHouse"])
        self.assertIn("--surface_align_loss_weight", by_name["RecessedRoofHouse"])
        self.assertIn("--part_align_loss_weight", by_name["LShapedHouse"])
        self.assertIn("--surface_align_loss_weight", by_name["LShapedHouse"])
        self.assertIn("--part_align_loss_weight", by_name["ShortRidgeHipRoofHouse"])
        self.assertNotIn("--surface_align_loss_weight", by_name["ShortRidgeHipRoofHouse"])
        self.assertNotIn("--part_align_loss_weight", by_name["FlatRoofHouse"])
        self.assertNotIn("--surface_align_loss_weight", by_name["FlatRoofHouse"])

        # LShapedHouse without lhouse_canonical gets part_align only, never surface_align
        args.lhouse_canonical = False
        l_cmd = train_runner.commands(args, next(r for r in train_runner.RECIPES if r[0] == "LShapedHouse"))[1]
        self.assertIn("--part_align_loss_weight", l_cmd)
        self.assertNotIn("--surface_align_loss_weight", l_cmd)

    def _run_cpu_dummy_train(self, class_name, targets, target_mode, params, cloud, canonical_align,
                             lhouse_canonical, indented_sym=False, part_w=0.4, surface_w=0.3):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            data_root = root / "data"
            log_dir = root / "log"
            for split in ("train", "val"):
                (data_root / split / class_name).mkdir(parents=True)
            (data_root / "metadata").mkdir()
            records = []
            for split in ("train", "val"):
                for i in range(4):
                    rel = f"{split}/{class_name}/s_{i}.txt"
                    pts = (cloud - cloud.mean(0)) / 12.0
                    np.savetxt(data_root / rel, pts, fmt="%.6f")
                    records.append({
                        "type": class_name,
                        "split": split,
                        "file": rel,
                        "params": dict(params, rz=0.0),
                        "pointCloudInfo": {
                            "bboxSize": np.ptp(cloud, axis=0).tolist(),
                            "scale": 12.0,
                            "normalization": "centered_by_mean_and_scaled_by_max_radius",
                        },
                    })
            meta_path = data_root / "metadata" / "sample_params.json"
            meta_path.write_text(json.dumps(records), encoding="utf-8")

            args = SimpleNamespace(
                mode="train",
                data_root=str(data_root),
                metadata=str(meta_path),
                class_name=class_name,
                targets=targets,
                target_mode=target_mode,
                log_dir=str(log_dir),
                cpu=True,
                seed=7,
                epochs=2,
                batch_size=2,
                lr=1e-3,
                weight_decay=0.0,
                smooth_l1_beta=1.0,
                target_weights=[],
                relative_loss_weight=0.0,
                relative_loss_eps=0.05,
                indented_symmetry_180=indented_sym,
                asym_ridge_symmetry_180=False,
                gabled_ridge_symmetry_180=False,
                geom_aux_targets=[],
                geom_loss_weight=0.0,
                coupled_geom_loss_weight=0.2,
                part_align_loss_weight=part_w,
                surface_align_loss_weight=surface_w,
                lhouse_corner_loss_weight=0.0,
                tower_profile_loss_weight=0.0,
                truncated_scale_balanced=False,
                train_jitter_sigma=0.0,
                random_rotate=False,
                aux_features=["bbox_x", "bbox_y", "bbox_z", "scale"],
                circular_targets=[],
                no_aux=False,
                normalize_points=True,
                canonical_align=canonical_align,
                lhouse_canonical=lhouse_canonical,
                canonical_aux_units="physical",
                lhouse_robust_bbox=False,
                robust_physical_bbox=False,
                wall_dropout_prob=0.0,
                use_normals=False,
                backbone="dummy",
                ptv3_grid_size=0.02,
                ptv3_patch_size=128,
                ptv3_flash=False,
                ptv3_dropout=0.0,
                num_points=64,
                num_workers=0,
                normal_workers=0,
                normal_backend="numpy",
                normal_threads=1,
                cache_points=True,
            )
            with patch.object(regression, "build_model", side_effect=lambda out_dim, *a, **kw: _TinyDummyNet(out_dim)), \
                 patch("builtins.print"):
                regression.train(args)

            cfg = json.loads((log_dir / "regression_config.json").read_text(encoding="utf-8"))
            with (log_dir / "train_history.csv").open("r", encoding="utf-8-sig") as f:
                rows = list(csv.reader(f))
            return cfg, rows

    def test_end_to_end_cpu_training_recessed_and_lhouse(self):
        cfg_r, rows_r = self._run_cpu_dummy_train(
            "RecessedRoofHouse",
            list(gal._REQUIRED_PART_TARGETS["RecessedRoofHouse"]),
            "bbox_residual",
            {"outerLength": 20.0, "outerWidth": 12.0, "outerHeight": 8.0, "innerHeight": 3.0,
             "leftMarginRatio": 0.2, "rightMarginRatio": 0.35, "frontMarginRatio": 0.2, "backMarginRatio": 0.3},
            _sample_recessed_surface_points(),
            canonical_align=True,
            lhouse_canonical=False,
        )
        self.assertEqual(cfg_r["part_align_loss_weight"], 0.4)
        self.assertEqual(cfg_r["surface_align_loss_weight"], 0.3)
        self.assertIn("train_part_align_loss", rows_r[0])
        self.assertIn("val_part_align_loss", rows_r[0])
        self.assertIn("train_surface_align_loss", rows_r[0])
        self.assertEqual(len(rows_r), 3)

        cfg_l, rows_l = self._run_cpu_dummy_train(
            "LShapedHouse",
            list(gal._REQUIRED_PART_TARGETS["LShapedHouse"]),
            "raw",
            {"outerLength": 20.0, "outerWidth": 14.0, "cutoutLengthRatio": 0.4,
             "cutoutWidthRatio": 0.5, "height": 6.0},
            _sample_lhouse_surface_points(),
            canonical_align=True,
            lhouse_canonical=True,
        )
        self.assertEqual(cfg_l["part_align_loss_weight"], 0.4)
        self.assertEqual(cfg_l["surface_align_loss_weight"], 0.3)
        self.assertIn("train_part_align_loss", rows_l[0])
        self.assertIn("train_surface_align_loss", rows_l[0])

        # Symmetry + part_align_loss runs cleanly without surface_align
        cfg_sym, rows_sym = self._run_cpu_dummy_train(
            "RecessedRoofHouse",
            list(gal._REQUIRED_PART_TARGETS["RecessedRoofHouse"]),
            "bbox_residual",
            {"outerLength": 20.0, "outerWidth": 12.0, "outerHeight": 8.0, "innerHeight": 3.0,
             "leftMarginRatio": 0.2, "rightMarginRatio": 0.35, "frontMarginRatio": 0.2, "backMarginRatio": 0.3},
            _sample_recessed_surface_points(),
            canonical_align=False,
            lhouse_canonical=False,
            indented_sym=True,
            part_w=0.4,
            surface_w=0.0,
        )
        self.assertEqual(cfg_sym["indented_symmetry_180"], True)
        self.assertIn("train_part_align_loss", rows_sym[0])

    def test_surface_align_requires_canonical_frame(self):
        with self.assertRaises(ValueError):
            self._run_cpu_dummy_train(
                "RecessedRoofHouse",
                list(gal._REQUIRED_PART_TARGETS["RecessedRoofHouse"]),
                "bbox_residual",
                {"outerLength": 20.0, "outerWidth": 12.0, "outerHeight": 8.0, "innerHeight": 3.0,
                 "leftMarginRatio": 0.2, "rightMarginRatio": 0.35, "frontMarginRatio": 0.2, "backMarginRatio": 0.3},
                _sample_recessed_surface_points(),
                canonical_align=False,
                lhouse_canonical=False,
                part_w=0.0,
                surface_w=0.3,
            )


if __name__ == "__main__":
    unittest.main()
