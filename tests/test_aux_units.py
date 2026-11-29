"""Prediction auxiliary features must match each checkpoint's training units."""

import json
from pathlib import Path
from types import SimpleNamespace
import unittest
from unittest.mock import patch

import numpy as np
import torch

from test_canonical_pipeline import regression


class AuxiliaryUnitTests(unittest.TestCase):
    names = ["bbox_x", "bbox_y", "bbox_z", "scale", "bbox_volume", "aspect_ratio_xy",
             "bbox_diagonal", "bbox_x_norm", "bbox_y_norm", "bbox_z_norm"]
    targets = ["outerLength", "outerWidth", "cutoutLengthRatio", "cutoutWidthRatio", "height"]
    scale = 10.0

    def setUp(self):
        self.local = np.array([[0, 0, 0], [20, 0, 5], [0, 10, 5], [12, 4, 5]], dtype=np.float32)
        self.physical = regression.rotate_points_z(self.local, 120) + [100, -50, 20]
        self.normalized = (self.physical - self.physical.mean(0)) / self.scale

    def record(self, normalized):
        info = {"bboxSize": np.ptp(self.physical, axis=0).tolist(), "scale": self.scale}
        if normalized:
            info["normalization"] = "centered_by_mean_and_scaled_by_max_radius"
        return {"type": "LShapedHouse", "split": "test", "file": "test/LShapedHouse/a.txt",
                "params": dict(zip(self.targets, [20, 10, .4, .6, 5]), rz=120),
                "pointCloudInfo": info}

    def dataset(self, normalized, units="physical", train=False, bbox_mode="full"):
        points = self.normalized if normalized else self.physical
        with patch.object(regression, "load_metadata", return_value=[self.record(normalized)]), \
             patch.object(regression, "load_txt_points", return_value=points), \
             patch.object(Path, "exists", return_value=True):
            return regression.ParamRegressionDataset(
                "data", "metadata.json", "LShapedHouse", "test", self.targets, 4, train=train,
                aux_names=self.names, canonical_align=True, lhouse_canonical=True,
                canonical_aux_units=units, canonical_bbox_mode=bbox_mode)

    def predict(self, normalized, units="physical", coordinates="declared", metadata=False,
                bbox_mode=None, robust_flag=False, class_name="LShapedHouse",
                canonical_align=True, target_mode="raw", input_scale=None):
        points = self.normalized if normalized else self.physical
        orientation = {"reliable": True, "status": "LHOUSE_DIRECTION_OK", "reason": "test direction",
                       "aligned_points": regression.rotate_points_z(points, -120),
                       "canonical_angle_deg": 120, "verdict": "PASS", "pca_ratio": 2,
                       "peak_concentration": 0, "n_ransac_segments": 0}
        checkpoint = {"class_name": class_name, "canonical_align": canonical_align, "lhouse_canonical": True,
                      "aux_names": self.names, "target_mode": target_mode}
        if units is not None:
            checkpoint["canonical_aux_units"] = units
        if bbox_mode is not None:
            checkpoint["canonical_bbox_mode"] = bbox_mode
        if coordinates == "declared":
            coordinates = "normalized" if normalized else "physical"
        captured = {}

        def model(batch, aux):
            captured["points"] = batch.numpy()
            captured["aux"] = aux.numpy()[0]
            return torch.tensor([[20, 10, .4, .6, 5]])

        loaded = (model, checkpoint, self.targets, torch.zeros(5), torch.ones(5),
                  torch.zeros(len(self.names)), torch.ones(len(self.names)))
        args = SimpleNamespace(log_dir="unused", cpu=True, input="a.txt", num_points=4,
                               canonical_align=False, input_coordinates=coordinates,
                               metadata="metadata.json", data_root="data",
                               scale=self.scale if input_scale is None else input_scale,
                               bbox_x=20, bbox_y=10, bbox_z=5, lhouse_robust_bbox=robust_flag)
        record = self.record(normalized)
        with patch.object(regression, "load_checkpoint", return_value=loaded), \
             patch.object(regression, "load_txt_points", return_value=points), \
             patch.object(regression, "canonical_orientation", return_value=orientation), \
             patch.object(regression, "sample_points", side_effect=lambda p, *a, **kw: p), \
             patch.object(Path, "exists", return_value=metadata), \
             patch.object(regression, "load_metadata", return_value=[record]), \
             patch.object(regression, "find_metadata_record", return_value=record), \
             patch("builtins.print") as printer:
            regression.predict(args)
        return captured, json.loads(printer.call_args.args[0])

    def test_dataset_uses_identical_scene_units_for_both_storage_formats(self):
        physical = self.dataset(False)
        normalized = self.dataset(True)
        np.testing.assert_allclose(physical.samples[0][2], normalized.samples[0][2], rtol=1e-5)
        expected = [20, 10, 5, 10, 1000, .5, np.sqrt(525), 2, 1, .5]
        np.testing.assert_allclose(normalized.samples[0][2], expected, rtol=1e-5)
        np.testing.assert_array_equal(physical.samples[0][1], normalized.samples[0][1])

    def test_train_and_test_have_the_same_auxiliary_contract(self):
        np.testing.assert_array_equal(self.dataset(True, train=True).samples[0][2],
                                      self.dataset(True, train=False).samples[0][2])

    def test_legacy_dataset_preserves_the_previous_normalized_span(self):
        legacy = self.dataset(True, units="legacy").samples[0][2]
        physical = self.dataset(True).samples[0][2]
        np.testing.assert_allclose(legacy[:3] * self.scale, physical[:3], rtol=1e-5)
        self.assertAlmostEqual(float(legacy[4]) * self.scale**3, float(physical[4]), places=2)

    def test_remote_style_predict_agrees_for_physical_and_normalized_inputs(self):
        physical, _ = self.predict(False)
        normalized, result = self.predict(True)
        np.testing.assert_allclose(physical["aux"], normalized["aux"], rtol=1e-5)
        np.testing.assert_allclose(physical["points"], normalized["points"], atol=1e-6)
        np.testing.assert_allclose(normalized["aux"], self.dataset(True).samples[0][2], rtol=1e-5)
        self.assertAlmostEqual(result["aux_features"]["bbox_volume"], 1000, places=2)

    def test_local_metadata_can_declare_the_input_storage_frame(self):
        direct, _ = self.predict(True)
        from_metadata, _ = self.predict(True, coordinates=None, metadata=True)
        np.testing.assert_array_equal(direct["aux"], from_metadata["aux"])

    def test_old_checkpoint_without_unit_marker_keeps_legacy_behavior(self):
        old, _ = self.predict(True, units=None, coordinates=None)
        np.testing.assert_allclose(old["aux"], self.dataset(True, units="legacy").samples[0][2], rtol=1e-5)

    def test_legacy_canonical_prediction_matches_normalized_training_features(self):
        expected = self.dataset(True, units="legacy").samples[0][2]
        for class_name in ("GableRoofHouse", "ShortRidgeHipRoofHouse", "PyramidalRoofHouse",
                           "FlatTopHipRoofHouse", "BarrelRoofHouse", "RecessedRoofHouse",
                           "AngledGableHouse", "FlatRoofHouse"):
            with self.subTest(class_name=class_name):
                physical, actual = self.predict(False, units="legacy", class_name=class_name)
                normalized, reference = self.predict(True, units="legacy", class_name=class_name)
                np.testing.assert_allclose(physical["aux"], expected, rtol=1e-5)
                np.testing.assert_allclose(physical["aux"], normalized["aux"], rtol=1e-5)
                np.testing.assert_allclose(physical["points"], normalized["points"], atol=1e-6)
                self.assertEqual(actual["params"], reference["params"])

    def test_old_checkpoint_with_declared_physical_input_also_converts_legacy_units(self):
        physical, _ = self.predict(False, units=None)
        normalized, _ = self.predict(True, units=None)
        np.testing.assert_allclose(physical["aux"], normalized["aux"], rtol=1e-5)

    def test_legacy_normalized_metadata_preserves_existing_predictions(self):
        direct, _ = self.predict(True, units="legacy")
        metadata, _ = self.predict(True, units="legacy", coordinates=None, metadata=True)
        np.testing.assert_array_equal(direct["aux"], metadata["aux"])

    def test_legacy_metadata_physical_input_matches_normalized_training_features(self):
        physical, _ = self.predict(False, units="legacy", coordinates=None, metadata=True)
        normalized, _ = self.predict(True, units="legacy", coordinates=None, metadata=True)
        np.testing.assert_allclose(physical["aux"], normalized["aux"], rtol=1e-5)

    def test_legacy_bbox_residual_prediction_uses_the_same_training_baseline(self):
        _, physical = self.predict(False, units="legacy", class_name="FlatRoofHouse",
                                   target_mode="bbox_residual")
        _, normalized = self.predict(True, units="legacy", class_name="FlatRoofHouse",
                                     target_mode="bbox_residual")
        np.testing.assert_allclose(list(physical["params"].values()),
                                   list(normalized["params"].values()), rtol=1e-5)

    def test_noncanonical_prediction_preserves_physical_metadata_auxiliary_features(self):
        physical, _ = self.predict(False, units="legacy", canonical_align=False)
        normalized, _ = self.predict(True, units="legacy", canonical_align=False)
        np.testing.assert_allclose(physical["aux"], normalized["aux"], rtol=1e-5)
        self.assertAlmostEqual(float(physical["aux"][4]), 1000, places=2)

    def test_legacy_physical_input_requires_a_valid_normalization_scale(self):
        for scale in (0, -1, float("nan"), float("inf")):
            with self.subTest(scale=scale), self.assertRaisesRegex(ValueError, "positive physical scale"):
                self.predict(False, units="legacy", input_scale=scale)

    def test_physical_checkpoint_rejects_undeclared_remote_input(self):
        with self.assertRaisesRegex(ValueError, "Declare input_coordinates"):
            self.predict(True, coordinates=None)

    def test_normalized_input_requires_a_valid_scale(self):
        for scale in (None, 0, -1, float("nan"), float("inf")):
            with self.subTest(scale=scale), self.assertRaisesRegex(ValueError, "positive physical scale"):
                regression.physical_bbox_size(self.normalized, "normalized", scale)

    def test_unknown_unit_version_is_not_silently_treated_as_legacy(self):
        with self.assertRaisesRegex(ValueError, "Unsupported canonical auxiliary units"):
            self.dataset(True, units="unknown")
        with patch.object(Path, "exists", return_value=True), \
             patch.object(torch, "load", return_value={"canonical_aux_units": "unknown"}), \
             self.assertRaisesRegex(ValueError, "Unsupported checkpoint"):
            regression.load_checkpoint(Path("unused"), torch.device("cpu"), SimpleNamespace())

    def add_outlier(self):
        self.local = np.vstack((np.tile(self.local, (250, 1)), [100, 100, 50])).astype(np.float32)
        self.physical = regression.rotate_points_z(self.local, 120) + [100, -50, 20]
        self.normalized = (self.physical - self.physical.mean(0)) / self.scale

    def test_robust_bbox_changes_xy_only_and_preserves_input(self):
        self.add_outlier()
        points = self.local.copy()
        mode = regression.LHOUSE_ROBUST_BBOX_MODE
        full = regression.physical_bbox_size(points, "physical")
        robust = regression.physical_bbox_size(points, "physical", bbox_mode=mode)
        np.testing.assert_array_equal(full, [100, 100, 50])
        np.testing.assert_array_equal(robust, [20, 10, 50])
        np.testing.assert_array_equal(points, self.local)

    def test_robust_train_test_predict_and_coordinate_units_agree(self):
        self.add_outlier()
        mode = regression.LHOUSE_ROBUST_BBOX_MODE
        expected = self.dataset(True, bbox_mode=mode).samples[0][2]
        for normalized in (False, True):
            dataset = self.dataset(normalized, train=True, bbox_mode=mode)
            np.testing.assert_allclose(dataset.samples[0][2], expected, rtol=1e-5, atol=1e-4)
            captured, result = self.predict(normalized, bbox_mode=mode)
            np.testing.assert_allclose(captured["aux"], expected, rtol=1e-5, atol=1e-4)
            full, _ = self.predict(normalized)
            np.testing.assert_array_equal(captured["points"], full["points"])
            np.testing.assert_array_equal(dataset.samples[0][1], self.dataset(normalized).samples[0][1])
            self.assertAlmostEqual(result["aux_features"]["bbox_x"], 20, places=3)
            self.assertAlmostEqual(result["aux_features"]["bbox_y"], 10, places=3)
            self.assertAlmostEqual(result["aux_features"]["bbox_z"], 50, places=3)
            self.assertAlmostEqual(result["aux_features"]["aspect_ratio_xy"], .5, places=4)

    def test_predict_flag_cannot_override_old_checkpoint_bbox(self):
        self.add_outlier()
        old, _ = self.predict(True)
        flagged, _ = self.predict(True, robust_flag=True)
        np.testing.assert_array_equal(flagged["aux"], old["aux"])
        np.testing.assert_allclose(old["aux"], self.dataset(True).samples[0][2], rtol=1e-5)

    def test_unknown_or_incompatible_bbox_checkpoint_fails_before_model_load(self):
        mode = regression.LHOUSE_ROBUST_BBOX_MODE
        with self.assertRaisesRegex(ValueError, "Unsupported canonical bbox mode"):
            regression.physical_bbox_size(self.local, "physical", bbox_mode="unknown")
        for units, name, canonical, lhouse in (("legacy", "LShapedHouse", True, True),
                                                ("physical", "FlatRoofHouse", True, True),
                                                ("physical", "LShapedHouse", False, True),
                                                ("physical", "LShapedHouse", True, False)):
            with self.subTest(units=units, name=name, canonical=canonical, lhouse=lhouse), \
                 self.assertRaisesRegex(ValueError, "Robust bbox requires"):
                regression.validate_canonical_bbox_mode(mode, name, canonical, lhouse, units)
        with self.assertRaisesRegex(ValueError, "Unsupported canonical bbox mode"):
            self.dataset(True, bbox_mode="unknown")
        for checkpoint in ({"canonical_bbox_mode": "unknown"},
                           {"canonical_bbox_mode": mode, "class_name": "FlatRoofHouse", "canonical_aux_units": "physical"}):
            with patch.object(Path, "exists", return_value=True), \
                 patch.object(torch, "load", return_value=checkpoint), \
                 self.assertRaises(ValueError):
                regression.load_checkpoint(Path("unused"), torch.device("cpu"), SimpleNamespace())

    def test_test_entry_point_uses_saved_bbox_mode(self):
        self.add_outlier()
        mode = regression.LHOUSE_ROBUST_BBOX_MODE
        dataset = self.dataset(True, bbox_mode=mode)
        checkpoint = {"class_name": "LShapedHouse", "canonical_align": True, "lhouse_canonical": True,
                      "canonical_aux_units": "physical", "canonical_bbox_mode": mode}
        args = SimpleNamespace(log_dir="unused", cpu=True, class_name=None, num_points=4,
                               metadata="metadata.json", data_root="data", split="test", batch_size=1,
                               test_orientation="metadata", circular_targets=[], lhouse_robust_bbox=False)
        metrics = {"pred": np.array([dataset.samples[0][1]]), "mae": np.zeros(5),
                   "rmse": np.zeros(5), "mape": np.zeros(5), "r2": np.ones(5)}
        with patch.object(regression, "load_checkpoint", return_value=(None, checkpoint, self.targets, None, None, None, None)), \
             patch.object(regression, "ParamRegressionDataset", return_value=dataset) as constructor, \
             patch.object(regression, "evaluate", return_value=metrics), \
             patch.object(regression, "save_metrics"), patch.object(regression, "save_predictions"), \
             patch.object(regression, "save_regression_report"), patch.object(regression, "save_regression_errors"), \
             patch.object(Path, "write_text"), patch("builtins.print"):
            regression.test(args)
        self.assertEqual(constructor.call_args.kwargs["canonical_bbox_mode"], mode)

    def test_physical_input_with_outlier_uses_robust_bbox_and_scale(self):
        # Build a clean 20x10x5 box (250*4 = 1000 points) plus 1 extreme XY outlier.
        base = np.array([[0, 0, 0], [20, 0, 5], [0, 10, 5], [20, 10, 5]], dtype=np.float32)
        clean_pts = np.tile(base, (250, 1))
        noisy_pts = np.vstack((clean_pts, [100.0, 100.0, 5.0])).astype(np.float32)

        # Robust XY span ignores the single outlier, while normalized mode retains full extent.
        robust_span = regression.robust_physical_bbox_span(noisy_pts)
        np.testing.assert_allclose(robust_span, [20.0, 10.0, 5.0], atol=1e-4)

        norm_clean = regression.normalize_points(clean_pts, robust_physical=True)
        norm_noisy = regression.normalize_points(noisy_pts, robust_physical=True)
        norm_unclamped = regression.normalize_points(noisy_pts, robust_physical=False)

        # Clamped robust normalization keeps the core cloud span close to clean_pts,
        # whereas unclamped normalization shrinks it dramatically because of the [100,100,5] outlier.
        clean_x_span = float(np.ptp(norm_clean[:, 0]))
        noisy_robust_x_span = float(np.ptp(norm_noisy[:-1, 0]))
        noisy_raw_x_span = float(np.ptp(norm_unclamped[:-1, 0]))
        self.assertGreater(noisy_robust_x_span, clean_x_span * 0.95)
        self.assertLess(noisy_raw_x_span, clean_x_span * 0.25)

        # Verify predict() applies robust bbox & normalization for physical coordinates
        # and leaves legacy normalized coordinates untouched.
        captured_phys, _ = self.predict(False, units="legacy", class_name="FlatRoofHouse")
        captured_norm, _ = self.predict(True, units="legacy", class_name="FlatRoofHouse")
        np.testing.assert_allclose(captured_phys["aux"], captured_norm["aux"], rtol=1e-5)

        # Now test predict() with >=100 physical points and an XY outlier under legacy units.
        self.add_outlier()
        self.local = noisy_pts
        self.physical = regression.rotate_points_z(self.local, 120) + [100, -50, 20]
        captured_outlier, _ = self.predict(False, units="legacy", class_name="FlatRoofHouse")
        # Legacy aux bbox_x / bbox_y / bbox_z are divided by self.scale (10.0) -> [2.0, 1.0, 0.5]
        np.testing.assert_allclose(captured_outlier["aux"][:3], [2.0, 1.0, 0.5], atol=1e-3)

    def test_stage2_bbox_residual_physical_aux_and_robust_bbox(self):
        mode = regression.BBOX_RESIDUAL_ROBUST_BBOX_MODE
        self.add_outlier()
        for class_name in regression.BBOX_RESIDUAL_CLASSES:
            with self.subTest(class_name=class_name):
                regression.validate_canonical_bbox_mode(mode, class_name, True, False, "physical")
                captured_phys, _ = self.predict(False, units="physical", bbox_mode=mode, class_name=class_name)
                captured_norm, _ = self.predict(True, units="physical", bbox_mode=mode, class_name=class_name)
                np.testing.assert_allclose(captured_phys["aux"], captured_norm["aux"], rtol=1e-5)
                np.testing.assert_allclose(captured_phys["aux"][:3], [20.0, 10.0, 50.0], atol=1e-3)
        with self.assertRaisesRegex(ValueError, "bbox_residual class"):
            regression.validate_canonical_bbox_mode(mode, "GableRoofHouse", True, False, "physical")

    def test_stage2_airborne_wall_dropout_preserves_roof_and_footing(self):
        # Construct 600 points: 100 footing (z=0.0), 300 lower wall (z=0.1..0.5), 200 roof (z=0.7..1.0)
        rng = np.random.default_rng(7)
        footing = np.column_stack((rng.uniform(-1, 1, 100), rng.uniform(-1, 1, 100), np.zeros(100)))
        wall = np.column_stack((rng.uniform(-1, 1, 300), rng.uniform(-1, 1, 300), rng.uniform(0.1, 0.5, 300)))
        roof = np.column_stack((rng.uniform(-1, 1, 200), rng.uniform(-1, 1, 200), rng.uniform(0.7, 1.0, 200)))
        pts = np.vstack((footing, wall, roof)).astype(np.float32)
        normals = np.zeros_like(pts)
        normals[:100, 2] = -1.0
        normals[100:400, 0] = 1.0  # vertical wall normals (|nz| < 0.45)
        normals[400:, 2] = 1.0

        thinned_pts, thinned_normals = regression.apply_airborne_wall_dropout(
            pts, normals, rng=np.random.default_rng(123), keep_ratio_range=(0.15, 0.15)
        )
        self.assertEqual(len(thinned_pts), len(thinned_normals))
        # Footing and roof points are untouched; wall points thinned from 300 -> 45
        self.assertEqual(int((thinned_pts[:, 2] <= 0.04).sum()), 100)
        self.assertEqual(int((thinned_pts[:, 2] >= 0.58).sum()), 200)
        self.assertEqual(int(((thinned_pts[:, 2] > 0.04) & (thinned_pts[:, 2] < 0.58)).sum()), 45)

    def test_stage2_train_ptv3_reg_command_generation(self):
        import sys
        scripts_dir = str(Path(__file__).resolve().parents[1] / "scripts")
        if scripts_dir not in sys.path:
            sys.path.insert(0, scripts_dir)
        try:
            import train_ptv3_reg
        finally:
            if scripts_dir in sys.path:
                sys.path.remove(scripts_dir)

        args = SimpleNamespace(
            data_root="E:/pointnet/datasets_aug",
            log_root="logs",
            run_tag="v15",
            batch_size=4,
            epochs=100,
            seed=42,
            num_workers=2,
            normal_workers=2,
            normal_backend="pcl",
            normal_threads=4,
            cache_points=True,
            ptv3_repo=None,
            canonical_align=True,
            lhouse_canonical=False,
            grid_size=0.02,
            patch_size=128,
            flash=False,
            truncated_scale_balanced=False,
            bbox_residual_physical_aux=True,
            wall_dropout_prob=0.18,
        )
        flat_recipe = next(r for r in train_ptv3_reg.RECIPES if r[0] == "FlatRoofHouse")
        gable_recipe = next(r for r in train_ptv3_reg.RECIPES if r[0] == "GableRoofHouse")
        _, flat_train, _ = train_ptv3_reg.commands(args, flat_recipe)
        _, gable_train, _ = train_ptv3_reg.commands(args, gable_recipe)
        self.assertIn("--canonical_aux_units", flat_train)
        self.assertIn("physical", flat_train)
        self.assertIn("--robust_physical_bbox", flat_train)
        self.assertIn("--wall_dropout_prob", flat_train)
        self.assertIn("0.18", flat_train)
        self.assertNotIn("--robust_physical_bbox", gable_train)
        self.assertIn("--wall_dropout_prob", gable_train)
        self.assertTrue(train_ptv3_reg.needs_geometry_test(args, flat_recipe))
        self.assertFalse(train_ptv3_reg.needs_geometry_test(args, gable_recipe))


if __name__ == "__main__":
    unittest.main()
