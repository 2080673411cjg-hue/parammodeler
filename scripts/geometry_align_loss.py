"""Differentiable local-part GIoU and focal point-to-surface alignment losses."""

from primitive_names import canonical_class_name

import torch
import torch.nn.functional as F

PART_ALIGNMENT_CLASSES = (
    "RecessedRoofHouse",
    "LShapedHouse",
    "FlatTopHipRoofHouse",
    "GableRoofHouse",
    "ShortRidgeHipRoofHouse",
)

SURFACE_ALIGNMENT_CLASSES = (
    "RecessedRoofHouse",
    "LShapedHouse",
    "FlatTopHipRoofHouse",
    "GableRoofHouse",
)

_REQUIRED_PART_TARGETS = {
    "RecessedRoofHouse": (
        "geom_footprint_long",
        "geom_footprint_short",
        "geom_total_height",
        "innerHeight",
        "geom_long_start_margin_ratio",
        "geom_long_end_margin_ratio",
        "geom_short_start_margin_ratio",
        "geom_short_end_margin_ratio",
    ),
    "LShapedHouse": (
        "outerLength",
        "outerWidth",
        "cutoutLengthRatio",
        "cutoutWidthRatio",
        "height",
    ),
    "FlatTopHipRoofHouse": (
        "geom_footprint_long",
        "geom_footprint_short",
        "geom_top_long_ratio",
        "geom_top_short_ratio",
        "geom_total_height",
        "wallRatio",
    ),
    "GableRoofHouse": (
        "length",
        "width",
        "totalHeight",
        "wallRatio",
        "ridgeRatio",
    ),
    "ShortRidgeHipRoofHouse": (
        "length",
        "width",
        "totalHeight",
        "wallRatio",
        "ridgeLength",
        "ridgeRatio",
    ),
}


def supports_part_alignment_loss(class_name, targets) -> bool:
    name = canonical_class_name(class_name)
    required = _REQUIRED_PART_TARGETS.get(name)
    if required is None:
        return False
    target_set = set(targets)
    return all(req in target_set for req in required)


def supports_surface_alignment_loss(class_name, targets, canonical_align=False,
                                    lhouse_canonical=False) -> bool:
    name = canonical_class_name(class_name)
    if name not in SURFACE_ALIGNMENT_CLASSES:
        return False
    if not canonical_align:
        return False
    if name == "LShapedHouse" and not lhouse_canonical:
        return False
    return supports_part_alignment_loss(name, targets)


def _col(values: torch.Tensor, idx: dict, name: str) -> torch.Tensor:
    return values[:, idx[name]]


def box_giou_loss(a_min: torch.Tensor, a_max: torch.Tensor,
                  b_min: torch.Tensor, b_max: torch.Tensor,
                  eps: float = 1e-6) -> torch.Tensor:
    """Compute per-sample 1 - GIoU (+ inversion penalty) for 2D/3D axis-aligned boxes."""
    b_lo = torch.minimum(b_min, b_max)
    b_hi = torch.maximum(b_min, b_max)
    b_extent = (b_hi - b_lo).clamp_min(eps)

    # Penalty when predicted box is inverted (a_min > a_max) so gradients restore validity.
    inversion = (a_min - a_max).clamp_min(0.0)
    inv_penalty = (inversion / b_extent).mean(dim=-1)

    a_lo = torch.minimum(a_min, a_max)
    a_hi = torch.maximum(a_min, a_max)
    a_span = (a_max - a_min).clamp_min(0.0)
    b_span = b_hi - b_lo

    inter_lo = torch.maximum(a_lo, b_lo)
    inter_hi = torch.minimum(a_hi, b_hi)
    inter_span = (inter_hi - inter_lo).clamp_min(0.0)

    inter_vol = inter_span.prod(dim=-1)
    a_vol = a_span.prod(dim=-1)
    b_vol = b_span.prod(dim=-1).clamp_min(eps)
    union_vol = (a_vol + b_vol - inter_vol).clamp_min(eps)
    iou = inter_vol / union_vol

    enc_lo = torch.minimum(a_lo, b_lo)
    enc_hi = torch.maximum(a_hi, b_hi)
    enc_vol = (enc_hi - enc_lo).clamp_min(eps).prod(dim=-1)
    giou = iou - (enc_vol - union_vol) / enc_vol
    return (1.0 - giou) + inv_penalty


def _rect_intersection_area(x1_a, y1_a, x2_a, y2_a, x1_b, y1_b, x2_b, y2_b) -> torch.Tensor:
    ix = (torch.minimum(x2_a, x2_b) - torch.maximum(x1_a, x1_b)).clamp_min(0.0)
    iy = (torch.minimum(y2_a, y2_b) - torch.maximum(y1_a, y1_b)).clamp_min(0.0)
    return ix * iy


def l_solid_2d_iou_loss(L_a: torch.Tensor, W_a: torch.Tensor,
                        x_a: torch.Tensor, y_a: torch.Tensor,
                        L_b: torch.Tensor, W_b: torch.Tensor,
                        x_b: torch.Tensor, y_b: torch.Tensor,
                        eps: float = 1e-6) -> torch.Tensor:
    """Closed-form 2D IoU loss between two L-shaped footprints (missing upper-right quadrant)."""
    L_b_c = L_b.clamp_min(eps)
    W_b_c = W_b.clamp_min(eps)
    L_a_c = L_a.clamp_min(eps)
    W_a_c = W_a.clamp_min(eps)

    oob_pen = (
        F.relu(-x_a) + F.relu(x_a - L_a_c)
    ) / L_b_c + (
        F.relu(-y_a) + F.relu(y_a - W_a_c)
    ) / W_b_c + (F.relu(-L_a) / L_b_c + F.relu(-W_a) / W_b_c)

    xc_a = x_a.clamp(min=0.0)
    xc_a = torch.minimum(xc_a, L_a_c)
    yc_a = y_a.clamp(min=0.0)
    yc_a = torch.minimum(yc_a, W_a_c)

    xc_b = torch.minimum(x_b.clamp(min=0.0), L_b_c)
    yc_b = torch.minimum(y_b.clamp(min=0.0), W_b_c)

    zero = torch.zeros_like(L_b_c)
    # Disjoint partition of L: main vertical strip [0, xc] x [0, W] + wing [xc, L] x [0, yc]
    inter = (
        _rect_intersection_area(zero, zero, xc_a, W_a_c, zero, zero, xc_b, W_b_c)
        + _rect_intersection_area(zero, zero, xc_a, W_a_c, xc_b, zero, L_b_c, yc_b)
        + _rect_intersection_area(xc_a, zero, L_a_c, yc_a, zero, zero, xc_b, W_b_c)
        + _rect_intersection_area(xc_a, zero, L_a_c, yc_a, xc_b, zero, L_b_c, yc_b)
    )
    area_a = xc_a * W_a_c + (L_a_c - xc_a) * yc_a
    area_b = xc_b * W_b_c + (L_b_c - xc_b) * yc_b
    union = (area_a + area_b - inter).clamp_min(eps)
    return (1.0 - inter / union) + oob_pen


def _dist_rect_z(pts: torch.Tensor, z0: torch.Tensor,
                 x1: torch.Tensor, x2: torch.Tensor,
                 y1: torch.Tensor, y2: torch.Tensor) -> torch.Tensor:
    """Distance from points (B, N, 3) to horizontal rectangle [x1,x2]x[y1,y2] at z=z0."""
    x_lo = torch.minimum(x1, x2).unsqueeze(1)
    x_hi = torch.maximum(x1, x2).unsqueeze(1)
    y_lo = torch.minimum(y1, y2).unsqueeze(1)
    y_hi = torch.maximum(y1, y2).unsqueeze(1)
    dx = F.relu(x_lo - pts[:, :, 0]) + F.relu(pts[:, :, 0] - x_hi)
    dy = F.relu(y_lo - pts[:, :, 1]) + F.relu(pts[:, :, 1] - y_hi)
    dz = pts[:, :, 2] - z0.unsqueeze(1)
    return torch.sqrt(dx * dx + dy * dy + dz * dz + 1e-8)


def _dist_rect_x(pts: torch.Tensor, x0: torch.Tensor,
                 y1: torch.Tensor, y2: torch.Tensor,
                 z1: torch.Tensor, z2: torch.Tensor) -> torch.Tensor:
    """Distance from points (B, N, 3) to vertical YZ rectangle [y1,y2]x[z1,z2] at x=x0."""
    y_lo = torch.minimum(y1, y2).unsqueeze(1)
    y_hi = torch.maximum(y1, y2).unsqueeze(1)
    z_lo = torch.minimum(z1, z2).unsqueeze(1)
    z_hi = torch.maximum(z1, z2).unsqueeze(1)
    dx = pts[:, :, 0] - x0.unsqueeze(1)
    dy = F.relu(y_lo - pts[:, :, 1]) + F.relu(pts[:, :, 1] - y_hi)
    dz = F.relu(z_lo - pts[:, :, 2]) + F.relu(pts[:, :, 2] - z_hi)
    return torch.sqrt(dx * dx + dy * dy + dz * dz + 1e-8)


def _dist_rect_y(pts: torch.Tensor, y0: torch.Tensor,
                 x1: torch.Tensor, x2: torch.Tensor,
                 z1: torch.Tensor, z2: torch.Tensor) -> torch.Tensor:
    """Distance from points (B, N, 3) to vertical XZ rectangle [x1,x2]x[z1,z2] at y=y0."""
    x_lo = torch.minimum(x1, x2).unsqueeze(1)
    x_hi = torch.maximum(x1, x2).unsqueeze(1)
    z_lo = torch.minimum(z1, z2).unsqueeze(1)
    z_hi = torch.maximum(z1, z2).unsqueeze(1)
    dx = F.relu(x_lo - pts[:, :, 0]) + F.relu(pts[:, :, 0] - x_hi)
    dy = pts[:, :, 1] - y0.unsqueeze(1)
    dz = F.relu(z_lo - pts[:, :, 2]) + F.relu(pts[:, :, 2] - z_hi)
    return torch.sqrt(dx * dx + dy * dy + dz * dz + 1e-8)


def _dist_sloped_y_quad(pts: torch.Tensor, x1: torch.Tensor, x2: torch.Tensor,
                        y1: torch.Tensor, z1: torch.Tensor,
                        y2: torch.Tensor, z2: torch.Tensor) -> torch.Tensor:
    """Distance to sloped plane spanning x in [x1,x2] from (y1,z1) to (y2,z2)."""
    x_lo = torch.minimum(x1, x2).unsqueeze(1)
    x_hi = torch.maximum(x1, x2).unsqueeze(1)
    dx = F.relu(x_lo - pts[:, :, 0]) + F.relu(pts[:, :, 0] - x_hi)

    vy = (y2 - y1).unsqueeze(1)
    vz = (z2 - z1).unsqueeze(1)
    seg_len_sq = (vy * vy + vz * vz).clamp_min(1e-6)
    t = (((pts[:, :, 1] - y1.unsqueeze(1)) * vy + (pts[:, :, 2] - z1.unsqueeze(1)) * vz) / seg_len_sq).clamp(0.0, 1.0)
    proj_y = y1.unsqueeze(1) + t * vy
    proj_z = z1.unsqueeze(1) + t * vz
    dy = pts[:, :, 1] - proj_y
    dz = pts[:, :, 2] - proj_z
    return torch.sqrt(dx * dx + dy * dy + dz * dz + 1e-8)


def _dist_hip_trapezoid_y(pts: torch.Tensor, y_eave: torch.Tensor, y_top: torch.Tensor,
                          z_eave: torch.Tensor, z_top: torch.Tensor,
                          x_eave_lo: torch.Tensor, x_eave_hi: torch.Tensor,
                          x_top_lo: torch.Tensor, x_top_hi: torch.Tensor) -> torch.Tensor:
    """Approximate differentiable distance to a front/back hip roof trapezoid."""
    vy = (y_top - y_eave).unsqueeze(1)
    vz = (z_top - z_eave).unsqueeze(1)
    seg_len_sq = (vy * vy + vz * vz).clamp_min(1e-6)
    t = (((pts[:, :, 1] - y_eave.unsqueeze(1)) * vy + (pts[:, :, 2] - z_eave.unsqueeze(1)) * vz) / seg_len_sq).clamp(0.0, 1.0)
    proj_y = y_eave.unsqueeze(1) + t * vy
    proj_z = z_eave.unsqueeze(1) + t * vz
    x_lo_t = x_eave_lo.unsqueeze(1) + t * (x_top_lo - x_eave_lo).unsqueeze(1)
    x_hi_t = x_eave_hi.unsqueeze(1) + t * (x_top_hi - x_eave_hi).unsqueeze(1)
    x_lo = torch.minimum(x_lo_t, x_hi_t)
    x_hi = torch.maximum(x_lo_t, x_hi_t)
    dx = F.relu(x_lo - pts[:, :, 0]) + F.relu(pts[:, :, 0] - x_hi)
    dy = pts[:, :, 1] - proj_y
    dz = pts[:, :, 2] - proj_z
    return torch.sqrt(dx * dx + dy * dy + dz * dz + 1e-8)


def _dist_hip_trapezoid_x(pts: torch.Tensor, x_eave: torch.Tensor, x_top: torch.Tensor,
                          z_eave: torch.Tensor, z_top: torch.Tensor,
                          y_eave_lo: torch.Tensor, y_eave_hi: torch.Tensor,
                          y_top_lo: torch.Tensor, y_top_hi: torch.Tensor) -> torch.Tensor:
    """Approximate differentiable distance to a left/right hip roof trapezoid."""
    vx = (x_top - x_eave).unsqueeze(1)
    vz = (z_top - z_eave).unsqueeze(1)
    seg_len_sq = (vx * vx + vz * vz).clamp_min(1e-6)
    t = (((pts[:, :, 0] - x_eave.unsqueeze(1)) * vx + (pts[:, :, 2] - z_eave.unsqueeze(1)) * vz) / seg_len_sq).clamp(0.0, 1.0)
    proj_x = x_eave.unsqueeze(1) + t * vx
    proj_z = z_eave.unsqueeze(1) + t * vz
    y_lo_t = y_eave_lo.unsqueeze(1) + t * (y_top_lo - y_eave_lo).unsqueeze(1)
    y_hi_t = y_eave_hi.unsqueeze(1) + t * (y_top_hi - y_eave_hi).unsqueeze(1)
    y_lo = torch.minimum(y_lo_t, y_hi_t)
    y_hi = torch.maximum(y_lo_t, y_hi_t)
    dx = pts[:, :, 0] - proj_x
    dy = F.relu(y_lo - pts[:, :, 1]) + F.relu(pts[:, :, 1] - y_hi)
    dz = pts[:, :, 2] - proj_z
    return torch.sqrt(dx * dx + dy * dy + dz * dz + 1e-8)


def _points_to_canonical_model_frame(points_xyz: torch.Tensor,
                                     L_true: torch.Tensor,
                                     W_true: torch.Tensor,
                                     H_true: torch.Tensor):
    """Map canonical normalized XYZ (B, N, 3) to [0, L_true] x [0, W_true] x [0, H_true]."""
    with torch.no_grad():
        pts = points_xyz.detach()
        if pts.shape[1] >= 100:
            xy_lo = torch.quantile(pts[:, :, :2], 0.005, dim=1)
            xy_hi = torch.quantile(pts[:, :, :2], 0.995, dim=1)
            z_lo = torch.quantile(pts[:, :, 2:3], 0.005, dim=1)
            z_hi = torch.quantile(pts[:, :, 2:3], 0.995, dim=1)
            lo = torch.cat((xy_lo, z_lo), dim=1)
            hi = torch.cat((xy_hi, z_hi), dim=1)
        else:
            lo = pts.min(dim=1).values
            hi = pts.max(dim=1).values
        span = (hi - lo).clamp_min(1e-5)
        unit = (pts - lo.unsqueeze(1)) / span.unsqueeze(1)
        valid = (unit >= -0.03).all(dim=-1) & (unit <= 1.03).all(dim=-1)
        dims = torch.stack((L_true.detach(), W_true.detach(), H_true.detach()), dim=1).clamp_min(1e-3)
        model_pts = unit * dims.unsqueeze(1)
    return model_pts, valid


def part_alignment_loss(pred_phys: torch.Tensor, true_phys: torch.Tensor,
                        class_name: str, targets, reduction: str = "mean") -> torch.Tensor:
    """Compute local-part 2D/3D GIoU alignment loss (0 at ground truth)."""
    name = canonical_class_name(class_name)
    if not supports_part_alignment_loss(name, targets):
        raise ValueError(f"Unsupported part alignment class/targets: {name}, {targets}")
    idx = {t: i for i, t in enumerate(targets)}

    if name == "RecessedRoofHouse":
        Lp = _col(pred_phys, idx, "geom_footprint_long").clamp_min(1e-3)
        Wp = _col(pred_phys, idx, "geom_footprint_short").clamp_min(1e-3)
        Hp = _col(pred_phys, idx, "geom_total_height").clamp_min(1e-3)
        hp_in = _col(pred_phys, idx, "innerHeight")
        sx_p = _col(pred_phys, idx, "geom_long_start_margin_ratio")
        ex_p = _col(pred_phys, idx, "geom_long_end_margin_ratio")
        sy_p = _col(pred_phys, idx, "geom_short_start_margin_ratio")
        ey_p = _col(pred_phys, idx, "geom_short_end_margin_ratio")

        Lt = _col(true_phys, idx, "geom_footprint_long").clamp_min(1e-3)
        Wt = _col(true_phys, idx, "geom_footprint_short").clamp_min(1e-3)
        Ht = _col(true_phys, idx, "geom_total_height").clamp_min(1e-3)
        ht_in = _col(true_phys, idx, "innerHeight")
        sx_t = _col(true_phys, idx, "geom_long_start_margin_ratio")
        ex_t = _col(true_phys, idx, "geom_long_end_margin_ratio")
        sy_t = _col(true_phys, idx, "geom_short_start_margin_ratio")
        ey_t = _col(true_phys, idx, "geom_short_end_margin_ratio")

        p_min = torch.stack((Lp * sx_p, Wp * sy_p, Hp - hp_in), dim=1)
        p_max = torch.stack((Lp * (1.0 - ex_p), Wp * (1.0 - ey_p), Hp), dim=1)
        t_min = torch.stack((Lt * sx_t, Wt * sy_t, Ht - ht_in), dim=1)
        t_max = torch.stack((Lt * (1.0 - ex_t), Wt * (1.0 - ey_t), Ht), dim=1)
        per_sample = 0.5 * box_giou_loss(p_min, p_max, t_min, t_max) + 0.5 * box_giou_loss(
            p_min[:, :2], p_max[:, :2], t_min[:, :2], t_max[:, :2]
        )
    elif name == "LShapedHouse":
        Lp = _col(pred_phys, idx, "outerLength").clamp_min(1e-3)
        Wp = _col(pred_phys, idx, "outerWidth").clamp_min(1e-3)
        rl_p = _col(pred_phys, idx, "cutoutLengthRatio")
        rw_p = _col(pred_phys, idx, "cutoutWidthRatio")
        Hp = _col(pred_phys, idx, "height").clamp_min(1e-3)

        Lt = _col(true_phys, idx, "outerLength").clamp_min(1e-3)
        Wt = _col(true_phys, idx, "outerWidth").clamp_min(1e-3)
        rl_t = _col(true_phys, idx, "cutoutLengthRatio")
        rw_t = _col(true_phys, idx, "cutoutWidthRatio")
        Ht = _col(true_phys, idx, "height").clamp_min(1e-3)

        xc_p, yc_p = Lp * (1.0 - rl_p), Wp * (1.0 - rw_p)
        xc_t, yc_t = Lt * (1.0 - rl_t), Wt * (1.0 - rw_t)
        zero = torch.zeros_like(Lp)
        cutout_loss = box_giou_loss(
            torch.stack((xc_p, yc_p, zero), dim=1),
            torch.stack((Lp, Wp, Hp), dim=1),
            torch.stack((xc_t, yc_t, zero), dim=1),
            torch.stack((Lt, Wt, Ht), dim=1),
        )
        solid_2d_loss = l_solid_2d_iou_loss(Lp, Wp, xc_p, yc_p, Lt, Wt, xc_t, yc_t)
        per_sample = 0.5 * cutout_loss + 0.5 * solid_2d_loss
    elif name == "FlatTopHipRoofHouse":
        Lp = _col(pred_phys, idx, "geom_footprint_long").clamp_min(1e-3)
        Wp = _col(pred_phys, idx, "geom_footprint_short").clamp_min(1e-3)
        rL_p = _col(pred_phys, idx, "geom_top_long_ratio")
        rW_p = _col(pred_phys, idx, "geom_top_short_ratio")
        Hp = _col(pred_phys, idx, "geom_total_height").clamp_min(1e-3)
        wr_p = _col(pred_phys, idx, "wallRatio")

        Lt = _col(true_phys, idx, "geom_footprint_long").clamp_min(1e-3)
        Wt = _col(true_phys, idx, "geom_footprint_short").clamp_min(1e-3)
        rL_t = _col(true_phys, idx, "geom_top_long_ratio")
        rW_t = _col(true_phys, idx, "geom_top_short_ratio")
        Ht = _col(true_phys, idx, "geom_total_height").clamp_min(1e-3)
        wr_t = _col(true_phys, idx, "wallRatio")

        p_min = torch.stack((0.5 * Lp * (1.0 - rL_p), 0.5 * Wp * (1.0 - rW_p), Hp * wr_p), dim=1)
        p_max = torch.stack((0.5 * Lp * (1.0 + rL_p), 0.5 * Wp * (1.0 + rW_p), Hp), dim=1)
        t_min = torch.stack((0.5 * Lt * (1.0 - rL_t), 0.5 * Wt * (1.0 - rW_t), Ht * wr_t), dim=1)
        t_max = torch.stack((0.5 * Lt * (1.0 + rL_t), 0.5 * Wt * (1.0 + rW_t), Ht), dim=1)
        per_sample = 0.5 * box_giou_loss(p_min, p_max, t_min, t_max) + 0.5 * box_giou_loss(
            p_min[:, :2], p_max[:, :2], t_min[:, :2], t_max[:, :2]
        )
    elif name == "GableRoofHouse":
        Lp = _col(pred_phys, idx, "length").clamp_min(1e-3)
        Wp = _col(pred_phys, idx, "width").clamp_min(1e-3)
        Hp = _col(pred_phys, idx, "totalHeight").clamp_min(1e-3)
        wr_p = _col(pred_phys, idx, "wallRatio")
        rr_p = _col(pred_phys, idx, "ridgeRatio")

        Lt = _col(true_phys, idx, "length").clamp_min(1e-3)
        Wt = _col(true_phys, idx, "width").clamp_min(1e-3)
        Ht = _col(true_phys, idx, "totalHeight").clamp_min(1e-3)
        wr_t = _col(true_phys, idx, "wallRatio")
        rr_t = _col(true_phys, idx, "ridgeRatio")

        zero = torch.zeros_like(Lp)
        left_loss = box_giou_loss(
            torch.stack((zero, Hp * wr_p), dim=1),
            torch.stack((Wp * rr_p, Hp), dim=1),
            torch.stack((zero, Ht * wr_t), dim=1),
            torch.stack((Wt * rr_t, Ht), dim=1),
        )
        right_loss = box_giou_loss(
            torch.stack((Wp * rr_p, Hp * wr_p), dim=1),
            torch.stack((Wp, Hp), dim=1),
            torch.stack((Wt * rr_t, Ht * wr_t), dim=1),
            torch.stack((Wt, Ht), dim=1),
        )
        roof_loss = box_giou_loss(
            torch.stack((zero, zero, Hp * wr_p), dim=1),
            torch.stack((Lp, Wp, Hp), dim=1),
            torch.stack((zero, zero, Ht * wr_t), dim=1),
            torch.stack((Lt, Wt, Ht), dim=1),
        )
        per_sample = 0.4 * left_loss + 0.4 * right_loss + 0.2 * roof_loss
    else:  # ShortRidgeHipRoofHouse
        Lp = _col(pred_phys, idx, "length").clamp_min(1e-3)
        Wp = _col(pred_phys, idx, "width").clamp_min(1e-3)
        Hp = _col(pred_phys, idx, "totalHeight").clamp_min(1e-3)
        wr_p = _col(pred_phys, idx, "wallRatio")
        rl_p = _col(pred_phys, idx, "ridgeLength")
        rr_p = _col(pred_phys, idx, "ridgeRatio")

        Lt = _col(true_phys, idx, "length").clamp_min(1e-3)
        Wt = _col(true_phys, idx, "width").clamp_min(1e-3)
        Ht = _col(true_phys, idx, "totalHeight").clamp_min(1e-3)
        wr_t = _col(true_phys, idx, "wallRatio")
        rl_t = _col(true_phys, idx, "ridgeLength")
        rr_t = _col(true_phys, idx, "ridgeRatio")

        zero = torch.zeros_like(Lp)
        x1_p, x2_p = 0.5 * (Lp - rl_p), 0.5 * (Lp + rl_p)
        x1_t, x2_t = 0.5 * (Lt - rl_t), 0.5 * (Lt + rl_t)
        left_loss = box_giou_loss(
            torch.stack((x1_p, zero, Hp * wr_p), dim=1),
            torch.stack((x2_p, Wp * rr_p, Hp), dim=1),
            torch.stack((x1_t, zero, Ht * wr_t), dim=1),
            torch.stack((x2_t, Wt * rr_t, Ht), dim=1),
        )
        right_loss = box_giou_loss(
            torch.stack((x1_p, Wp * rr_p, Hp * wr_p), dim=1),
            torch.stack((x2_p, Wp, Hp), dim=1),
            torch.stack((x1_t, Wt * rr_t, Ht * wr_t), dim=1),
            torch.stack((x2_t, Wt, Ht), dim=1),
        )
        per_sample = 0.5 * left_loss + 0.5 * right_loss

    if reduction == "none":
        return per_sample
    if reduction == "mean":
        return per_sample.mean()
    raise ValueError(f"Unsupported reduction: {reduction}")


def point_surface_alignment_loss(points_xyz: torch.Tensor,
                                 pred_phys: torch.Tensor,
                                 true_phys: torch.Tensor,
                                 class_name: str,
                                 targets,
                                 reduction: str = "mean") -> torch.Tensor:
    """Focal point-to-predicted-surface distance penalty emphasizing local geometry."""
    name = canonical_class_name(class_name)
    if name not in SURFACE_ALIGNMENT_CLASSES or not supports_part_alignment_loss(name, targets):
        raise ValueError(f"Unsupported surface alignment class/targets: {name}, {targets}")
    idx = {t: i for i, t in enumerate(targets)}

    if name == "RecessedRoofHouse":
        Lt = _col(true_phys, idx, "geom_footprint_long").clamp_min(1e-3)
        Wt = _col(true_phys, idx, "geom_footprint_short").clamp_min(1e-3)
        Ht = _col(true_phys, idx, "geom_total_height").clamp_min(1e-3)
        pts, valid = _points_to_canonical_model_frame(points_xyz, Lt, Wt, Ht)

        L = _col(pred_phys, idx, "geom_footprint_long").clamp_min(1e-3)
        W = _col(pred_phys, idx, "geom_footprint_short").clamp_min(1e-3)
        H = _col(pred_phys, idx, "geom_total_height").clamp_min(1e-3)
        h_in = _col(pred_phys, idx, "innerHeight")
        x1 = L * _col(pred_phys, idx, "geom_long_start_margin_ratio")
        x2 = L * (1.0 - _col(pred_phys, idx, "geom_long_end_margin_ratio"))
        y1 = W * _col(pred_phys, idx, "geom_short_start_margin_ratio")
        y2 = W * (1.0 - _col(pred_phys, idx, "geom_short_end_margin_ratio"))
        zf = H - h_in
        zero = torch.zeros_like(L)

        dists = torch.stack((
            _dist_rect_y(pts, zero, zero, L, zero, H),
            _dist_rect_y(pts, W, zero, L, zero, H),
            _dist_rect_x(pts, zero, zero, W, zero, H),
            _dist_rect_x(pts, L, zero, W, zero, H),
            _dist_rect_z(pts, H, zero, L, zero, y1),
            _dist_rect_z(pts, H, zero, L, y2, W),
            _dist_rect_z(pts, H, zero, x1, y1, y2),
            _dist_rect_z(pts, H, x2, L, y1, y2),
            _dist_rect_z(pts, zf, x1, x2, y1, y2),
            _dist_rect_y(pts, y1, x1, x2, zf, H),
            _dist_rect_y(pts, y2, x1, x2, zf, H),
            _dist_rect_x(pts, x1, y1, y2, zf, H),
            _dist_rect_x(pts, x2, y1, y2, zf, H),
        ), dim=-1)
        point_err = dists.min(dim=-1).values

        with torch.no_grad():
            tx1 = (Lt * _col(true_phys, idx, "geom_long_start_margin_ratio")).unsqueeze(1)
            tx2 = (Lt * (1.0 - _col(true_phys, idx, "geom_long_end_margin_ratio"))).unsqueeze(1)
            ty1 = (Wt * _col(true_phys, idx, "geom_short_start_margin_ratio")).unsqueeze(1)
            ty2 = (Wt * (1.0 - _col(true_phys, idx, "geom_short_end_margin_ratio"))).unsqueeze(1)
            tzf = (Ht - _col(true_phys, idx, "innerHeight")).unsqueeze(1)
            pad_xy = 0.05 * torch.minimum(Lt, Wt).unsqueeze(1)
            pad_z = 0.05 * Ht.unsqueeze(1)
            in_recess = (
                (pts[:, :, 0] >= tx1 - pad_xy) & (pts[:, :, 0] <= tx2 + pad_xy)
                & (pts[:, :, 1] >= ty1 - pad_xy) & (pts[:, :, 1] <= ty2 + pad_xy)
                & (pts[:, :, 2] >= tzf - pad_z) & (pts[:, :, 2] < Ht.unsqueeze(1) - 0.5 * pad_z)
            )
            on_roof = pts[:, :, 2] >= Ht.unsqueeze(1) - pad_z
            weights = torch.where(in_recess, 4.0, torch.where(on_roof, 2.0, 1.0))

    elif name == "LShapedHouse":
        Lt = _col(true_phys, idx, "outerLength").clamp_min(1e-3)
        Wt = _col(true_phys, idx, "outerWidth").clamp_min(1e-3)
        Ht = _col(true_phys, idx, "height").clamp_min(1e-3)
        pts, valid = _points_to_canonical_model_frame(points_xyz, Lt, Wt, Ht)

        L = _col(pred_phys, idx, "outerLength").clamp_min(1e-3)
        W = _col(pred_phys, idx, "outerWidth").clamp_min(1e-3)
        H = _col(pred_phys, idx, "height").clamp_min(1e-3)
        xc = L * (1.0 - _col(pred_phys, idx, "cutoutLengthRatio"))
        yc = W * (1.0 - _col(pred_phys, idx, "cutoutWidthRatio"))
        zero = torch.zeros_like(L)

        dists = torch.stack((
            _dist_rect_y(pts, zero, zero, L, zero, H),
            _dist_rect_x(pts, zero, zero, W, zero, H),
            _dist_rect_y(pts, W, zero, xc, zero, H),
            _dist_rect_x(pts, L, zero, yc, zero, H),
            _dist_rect_x(pts, xc, yc, W, zero, H),
            _dist_rect_y(pts, yc, xc, L, zero, H),
            _dist_rect_z(pts, H, zero, xc, zero, W),
            _dist_rect_z(pts, H, xc, L, zero, yc),
        ), dim=-1)
        # Penalize predicting a cutout region that swallows real solid points.
        inside_outer_z = (pts[:, :, 2] <= (H + 0.05 * Ht).unsqueeze(1)).to(pts.dtype)
        intrusion = inside_outer_z * torch.minimum(
            F.relu(pts[:, :, 0] - xc.unsqueeze(1)),
            F.relu(pts[:, :, 1] - yc.unsqueeze(1)),
        )
        point_err = dists.min(dim=-1).values + 1.5 * intrusion

        with torch.no_grad():
            txc = (Lt * (1.0 - _col(true_phys, idx, "cutoutLengthRatio"))).unsqueeze(1)
            tyc = (Wt * (1.0 - _col(true_phys, idx, "cutoutWidthRatio"))).unsqueeze(1)
            pad_xy = 0.08 * torch.minimum(Lt, Wt).unsqueeze(1)
            near_notch = (
                ((pts[:, :, 0] - txc).abs() <= pad_xy) & (pts[:, :, 1] >= tyc - pad_xy)
            ) | (
                ((pts[:, :, 1] - tyc).abs() <= pad_xy) & (pts[:, :, 0] >= txc - pad_xy)
            )
            on_roof = pts[:, :, 2] >= 0.90 * Ht.unsqueeze(1)
            weights = torch.where(near_notch, 4.0, torch.where(on_roof, 2.0, 1.0))

    elif name == "FlatTopHipRoofHouse":
        Lt = _col(true_phys, idx, "geom_footprint_long").clamp_min(1e-3)
        Wt = _col(true_phys, idx, "geom_footprint_short").clamp_min(1e-3)
        Ht = _col(true_phys, idx, "geom_total_height").clamp_min(1e-3)
        pts, valid = _points_to_canonical_model_frame(points_xyz, Lt, Wt, Ht)

        L = _col(pred_phys, idx, "geom_footprint_long").clamp_min(1e-3)
        W = _col(pred_phys, idx, "geom_footprint_short").clamp_min(1e-3)
        rL = _col(pred_phys, idx, "geom_top_long_ratio")
        rW = _col(pred_phys, idx, "geom_top_short_ratio")
        H = _col(pred_phys, idx, "geom_total_height").clamp_min(1e-3)
        Hw = H * _col(pred_phys, idx, "wallRatio")
        x1, x2 = 0.5 * L * (1.0 - rL), 0.5 * L * (1.0 + rL)
        y1, y2 = 0.5 * W * (1.0 - rW), 0.5 * W * (1.0 + rW)
        zero = torch.zeros_like(L)

        dists = torch.stack((
            _dist_rect_y(pts, zero, zero, L, zero, Hw),
            _dist_rect_y(pts, W, zero, L, zero, Hw),
            _dist_rect_x(pts, zero, zero, W, zero, Hw),
            _dist_rect_x(pts, L, zero, W, zero, Hw),
            _dist_rect_z(pts, H, x1, x2, y1, y2),
            _dist_hip_trapezoid_y(pts, zero, y1, Hw, H, zero, L, x1, x2),
            _dist_hip_trapezoid_y(pts, W, y2, Hw, H, zero, L, x1, x2),
            _dist_hip_trapezoid_x(pts, zero, x1, Hw, H, zero, W, y1, y2),
            _dist_hip_trapezoid_x(pts, L, x2, Hw, H, zero, W, y1, y2),
        ), dim=-1)
        point_err = dists.min(dim=-1).values

        with torch.no_grad():
            Hwt = (Ht * _col(true_phys, idx, "wallRatio")).unsqueeze(1)
            on_roof = pts[:, :, 2] >= 0.85 * Hwt
            weights = torch.where(on_roof, 3.0, 1.0)

    else:  # GableRoofHouse
        Lt = _col(true_phys, idx, "length").clamp_min(1e-3)
        Wt = _col(true_phys, idx, "width").clamp_min(1e-3)
        Ht = _col(true_phys, idx, "totalHeight").clamp_min(1e-3)
        pts, valid = _points_to_canonical_model_frame(points_xyz, Lt, Wt, Ht)

        L = _col(pred_phys, idx, "length").clamp_min(1e-3)
        W = _col(pred_phys, idx, "width").clamp_min(1e-3)
        H = _col(pred_phys, idx, "totalHeight").clamp_min(1e-3)
        Hw = H * _col(pred_phys, idx, "wallRatio")
        ry = W * _col(pred_phys, idx, "ridgeRatio")
        zero = torch.zeros_like(L)

        dists = torch.stack((
            _dist_rect_y(pts, zero, zero, L, zero, Hw),
            _dist_rect_y(pts, W, zero, L, zero, Hw),
            _dist_rect_x(pts, zero, zero, W, zero, H),
            _dist_rect_x(pts, L, zero, W, zero, H),
            _dist_sloped_y_quad(pts, zero, L, zero, Hw, ry, H),
            _dist_sloped_y_quad(pts, zero, L, ry, H, W, Hw),
        ), dim=-1)
        point_err = dists.min(dim=-1).values

        with torch.no_grad():
            Hwt = (Ht * _col(true_phys, idx, "wallRatio")).unsqueeze(1)
            on_roof = pts[:, :, 2] >= 0.85 * Hwt
            weights = torch.where(on_roof, 3.0, 1.0)

    diag = torch.sqrt(Lt * Lt + Wt * Wt + Ht * Ht).clamp_min(1e-3).unsqueeze(1)
    norm_err = 10.0 * point_err / diag
    robust_err = F.smooth_l1_loss(norm_err, torch.zeros_like(norm_err), beta=0.05, reduction="none")
    weights = weights * valid.to(weights.dtype)
    denom = weights.sum(dim=1).clamp_min(1e-6)
    per_sample = (robust_err * weights).sum(dim=1) / denom

    if reduction == "none":
        return per_sample
    if reduction == "mean":
        return per_sample.mean()
    raise ValueError(f"Unsupported reduction: {reduction}")
