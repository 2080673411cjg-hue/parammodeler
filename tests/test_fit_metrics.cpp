#include "../parammodeler_fit_metrics.h"
#include <QElapsedTimer>
#include <cassert>
#include <iostream>
#include <limits>

static void near( double actual, double expected, double tolerance = 1e-6 )
{
  assert( std::abs( actual - expected ) < tolerance );
}

int main()
{
  using namespace ParamModelerFit;
  const Triangle triangle { { 0, 0, 0 }, { 1, 0, 0 }, { 0, 1, 0 } };
  near( triangleSquaredDistance( { .2, .2, 0 }, triangle ), 0 );
  near( triangleSquaredDistance( { .2, .2, 2 }, triangle ), 4 );
  near( triangleSquaredDistance( { 1, 1, 0 }, triangle ), .5 );
  near( triangleSquaredDistance( { -1, -1, 0 }, triangle ), 2 );
  near( triangleSquaredDistance( { 1, 1, 2 }, triangle ), 4.5 );
  near( triangleSquaredDistance( { .5, 1, 0 }, { { 0, 0, 0 }, { 1, 0, 0 }, { 1, 0, 0 } } ), 1 );
  near( triangleSquaredDistance( { 0, 0, 2 }, { { 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } } ), 4 );

  MeshData mesh;
  mesh.addTriangle( { 0, 0, 0 }, { 1, 0, 0 }, { 0, 1, 0 } );
  QMatrix4x4 identity;
  const QVector<QVector3D> points { { .2f, .2f, 0 }, { .2f, .2f, 1 }, { .2f, .2f, 3 } };
  auto metrics = evaluate( mesh, points, identity );
  assert( metrics.count == 3 );
  near( metrics.rmse, std::sqrt( 10.0 / 3 ) );
  near( metrics.p95, 3 );
  assert( evaluate( MeshData(), points, identity ).count == 0 );
  assert( evaluate( mesh, {}, identity ).count == 0 );

  QMatrix4x4 pose;
  pose.translate( 4, -3, 2 );
  pose.rotate( 15, 1, 0, 0 );
  pose.rotate( 20, 0, 1, 0 );
  pose.rotate( 63, 0, 0, 1 );
  QVector<QVector3D> moved;
  for ( const auto &point : points )
    moved.append( pose.map( point ) );
  metrics = evaluate( mesh, moved, pose );
  near( metrics.rmse, std::sqrt( 10.0 / 3 ), 1e-5 );
  near( metrics.p95, 3, 1e-5 );
  QMatrix4x4 shifted;
  shifted.translate( 0, 0, 1 );
  near( evaluate( mesh, { { .2f, .2f, 0 } }, shifted ).rmse, 1 );

  // Initial geometry/pose/sample stay frozen during fine tuning and when the
  // caller changes its data. A new tolerance re-evaluates that same snapshot.
  MeshData initialMesh = mesh;
  QVector<QVector3D> initialPoints { { .2f, .2f, 0 }, { .2f, .2f, .125f }, { .2f, .2f, .25f } };
  QMatrix4x4 initialPose;
  Baseline baseline( initialMesh, initialPoints, initialPose );
  const auto initial = baseline.metrics( .125 );
  assert( initial.count == 3 && initial.surfaceCount == 2 );
  QMatrix4x4 adjustedPose;
  adjustedPose.translate( 0, 0, .125 );
  const auto adjusted = evaluate( initialMesh, initialPoints, adjustedPose, .125 );
  assert( adjusted.surfaceCount == 3 && adjusted.rmse < initial.rmse );
  // Display coloring uses the full cloud, including points outside the statistics sample.
  const QVector<QVector3D> displayPoints { initialPoints[1], initialPoints[2], { .2f, .2f, .375f } };
  QVector<bool> surfaceFit;
  QVector<int> fitBuckets;
  evaluate( initialMesh, initialPoints, initialPose, .125, displayPoints, &surfaceFit, &fitBuckets );
  assert( ( surfaceFit == QVector<bool>{ true, false, false } ) );
  assert( ( fitBuckets == QVector<int>{ 3, 7, 7 } ) );
  evaluate( initialMesh, initialPoints, adjustedPose, .125, displayPoints, &surfaceFit, &fitBuckets );
  assert( ( surfaceFit == QVector<bool>{ true, true, false } ) );
  assert( ( fitBuckets == QVector<int>{ 0, 3, 7 } ) );
  evaluate( initialMesh, initialPoints, adjustedPose, .25, displayPoints, &surfaceFit, &fitBuckets );
  assert( ( surfaceFit == QVector<bool>{ true, true, true } ) );
  assert( ( fitBuckets == QVector<int>{ 0, 2, 3 } ) );
  evaluate( MeshData(), initialPoints, adjustedPose, .25, displayPoints, &surfaceFit, &fitBuckets );
  assert( surfaceFit.isEmpty() && fitBuckets.isEmpty() );
  initialMesh.vertices[0].setZ( 10 );
  initialPoints[0].setZ( 10 );
  initialPose.translate( 0, 0, 10 );
  near( baseline.metrics( .125 ).rmse, initial.rmse );
  assert( baseline.metrics( .25 ).surfaceCount == 3 );
  near( baseline.metrics( .25 ).rmse, initial.rmse );
  assert( baseline.metrics( .125 ).surfaceCount == 2 );
  assert( baseline.metrics( 0 ).surfaceCount == 1 );
  baseline = Baseline( mesh, { { .2f, .2f, 0 } }, identity );
  assert( baseline.metrics( .125 ).count == 1 );
  near( baseline.metrics( .125 ).rmse, 0 );
  assert( baseline.metrics( .125 ).surfaceCount == 1 );
  std::cout << "Fit comparison PASS: frozen geometry, pose/sample, shared tolerance, new baseline\n";

  moved.append( { std::numeric_limits<float>::quiet_NaN(), 0, 0 } );
  assert( evaluate( mesh, moved, pose ).count == 3 );
  QVector<QVector3D> outliers( 100, { .2f, .2f, 0 } );
  outliers[0].setZ( 10 );
  metrics = evaluate( mesh, outliers, identity );
  near( metrics.rmse, 1 );
  near( metrics.p95, 0 );

  MeshData dense;
  for ( int i = 0; i < 64; ++i )
    for ( int j = 0; j < 32; ++j )
      dense.addQuad( { float( i ), float( j ), 0 }, { float( i + 1 ), float( j ), 0 },
                     { float( i + 1 ), float( j + 1 ), 0 }, { float( i ), float( j + 1 ), 0 } );
  QVector<QVector3D> sample;
  for ( int i = 0; i < 2048; ++i )
    sample.append( { float( i % 64 ) + .2f, float( i / 64 ) + .2f, .1f } );
  QElapsedTimer timer;
  timer.start();
  for ( int i = 0; i < 10; ++i )
    near( evaluate( dense, sample, identity ).rmse, .1 );
  std::cout << "Fit metrics PASS; 4096 triangles / 2048 points: " << timer.elapsed() / 10.0 << " ms/update\n";

  MeshData box;
  box.addQuad( { 0, 0, 0 }, { 0, 1, 0 }, { 1, 1, 0 }, { 1, 0, 0 } );
  box.addQuad( { 0, 0, 1 }, { 1, 0, 1 }, { 1, 1, 1 }, { 0, 1, 1 } );
  box.addQuad( { 0, 0, 0 }, { 1, 0, 0 }, { 1, 0, 1 }, { 0, 0, 1 } );
  box.addQuad( { 1, 0, 0 }, { 1, 1, 0 }, { 1, 1, 1 }, { 1, 0, 1 } );
  box.addQuad( { 1, 1, 0 }, { 0, 1, 0 }, { 0, 1, 1 }, { 1, 1, 1 } );
  box.addQuad( { 0, 1, 0 }, { 0, 0, 0 }, { 0, 0, 1 }, { 0, 1, 1 } );
  QVector<QVector3D> classified { { 1.125f, .5f, .5f }, { 1.25f, .5f, .5f }, { .5f, .5f, .5f } };
  metrics = evaluate( box, classified, identity, .125 );
  assert( metrics.solidAvailable && metrics.surfaceCount == 1 && metrics.outsideCount == 1 && metrics.insideCount == 1 );
  assert( metrics.surfaceCount + metrics.outsideCount + metrics.insideCount == metrics.count );
  evaluate( box, classified, identity, .125, classified, &surfaceFit );
  assert( ( surfaceFit == QVector<bool>{ true, false, false } ) );
  near( metrics.percentage( metrics.surfaceCount ) + metrics.percentage( metrics.outsideCount ) + metrics.percentage( metrics.insideCount ), 100 );
  // Winding is not trusted: several legacy primitive faces have reversed normals.
  for ( int i = 0; i < box.indices.size(); i += 6 ) std::swap( box.indices[i], box.indices[i + 1] );
  metrics = evaluate( box, classified, identity, .125 );
  assert( metrics.solidAvailable && metrics.insideCount == 1 && metrics.outsideCount == 1 );
  QVector<QVector3D> posed;
  for ( const auto &point : classified ) posed.append( pose.map( point ) );
  metrics = evaluate( box, posed, pose, .126 );
  assert( metrics.solidAvailable && metrics.surfaceCount == 1 && metrics.insideCount == 1 && metrics.outsideCount == 1 );
  auto broader = evaluate( box, classified, identity, .3 );
  assert( broader.surfaceCount == 2 && broader.insideCount == 1 && broader.outsideCount == 0 );
  // Non-finite samples do not enter either the denominator or the categories.
  classified.append( { std::numeric_limits<float>::quiet_NaN(), 0, 0 } );
  metrics = evaluate( box, classified, identity, .125 );
  assert( metrics.count == 3 );
  auto open = evaluate( mesh, points, identity, .1 );
  assert( !open.solidAvailable && open.surfaceCount == 1 && open.insideCount == 0 && open.outsideCount == 0 );
  box.indices.resize( box.indices.size() - 6 );
  assert( !evaluate( box, classified, identity, .125 ).solidAvailable );
  std::cout << "Fit categories PASS: tolerance, pose, reversed normals, finite counts, open-mesh fallback\n";

  // Verify single-parameter simulated annealing energy and quantization helpers.
  assert( quantizeAnnealingValue( 10.236, 5.0, 15.0, 0.01 ) == 10.24 );
  assert( quantizeAnnealingValue( 3.0, 5.0, 15.0, 0.01 ) == 5.0 );
  Metrics betterFit, worseFit;
  betterFit.count = 100;
  betterFit.rmse = 0.04;
  betterFit.surfaceCount = 92;
  worseFit.count = 100;
  worseFit.rmse = 0.15;
  worseFit.surfaceCount = 60;
  for ( AnnealingObjective obj : { AnnealingObjective::HybridRmseAndFit,
                                   AnnealingObjective::MinimizeRmse,
                                   AnnealingObjective::MaximizeSurfaceFit } )
  {
    assert( annealingEnergy( betterFit, 0.10, obj ) < annealingEnergy( worseFit, 0.10, obj ) );
  }
  assert( std::abs( cauchyAnnealingDelta( 0.5, 0.5, 2.0 ) ) < 1e-6 );
  assert( cauchyAnnealingDelta( 0.9, 0.5, 2.0 ) > 0.0 );
  assert( cauchyAnnealingDelta( 0.1, 0.5, 2.0 ) < 0.0 );

  // Verify axial quantiles, overhang penalty, and two-end alternating recovery on a doubly misaligned cuboid.
  auto makeBox = []( float L, float W, float H ) {
    MeshData b;
    b.addQuad( { 0, 0, 0 }, { 0, W, 0 }, { L, W, 0 }, { L, 0, 0 } );
    b.addQuad( { 0, 0, H }, { L, 0, H }, { L, W, H }, { 0, W, H } );
    b.addQuad( { 0, 0, 0 }, { L, 0, 0 }, { L, 0, H }, { 0, 0, H } );
    b.addQuad( { L, 0, 0 }, { L, W, 0 }, { L, W, H }, { L, 0, H } );
    b.addQuad( { L, W, 0 }, { 0, W, 0 }, { 0, W, H }, { L, W, H } );
    b.addQuad( { 0, W, 0 }, { 0, 0, 0 }, { 0, 0, H }, { 0, W, H } );
    return b;
  };
  QVector<QVector3D> trueCloud;
  for ( int i = 0; i <= 20; ++i )
  {
    const float x = 1.0f + 10.0f * ( i / 20.0f );
    trueCloud.append( { x, 0.0f, 3.0f } );
    trueCloud.append( { x, 6.0f, 3.0f } );
  }
  for ( int j = 0; j <= 12; ++j )
  {
    const float y = 6.0f * ( j / 12.0f );
    trueCloud.append( { 1.0f, y, 1.5f } );
    trueCloud.append( { 11.0f, y, 1.5f } );
  }
  double axialLow = 0.0, axialHigh = 0.0;
  assert( computeAxialQuantiles( trueCloud, { 1, 0, 0 }, axialLow, axialHigh ) );
  assert( axialLow >= 0.99 && axialLow <= 1.05 && axialHigh >= 10.95 && axialHigh <= 11.01 );
  near( axialOverhangPenalty( 1.0, 10.0, axialLow, axialHigh, 0.1 ), 0.0 );
  assert( axialOverhangPenalty( 1.0, 11.5, axialLow, axialHigh, 0.1 ) > 1.0 );

  // Initial state has BOTH ends misaligned: tx=1.6 (off by +0.6m) and L=8.4 (right end at 10.0 vs true 11.0).
  double curTx = 1.6, curL = 8.4;
  auto scoreBox = [&]( double tx, double len ) {
    QMatrix4x4 p;
    p.translate( static_cast<float>( tx ), 0.0f, 0.0f );
    const Metrics m = evaluate( makeBox( static_cast<float>( len ), 6.0f, 3.0f ), trueCloud, p, 0.1 );
    return annealingEnergy( m, 0.1, AnnealingObjective::HybridRmseAndFit ) +
           axialOverhangPenalty( tx, len, axialLow, axialHigh, 0.1 );
  };
  double bestE = scoreBox( curTx, curL );
  // Single-end scan (lower fixed) cannot repair the misaligned left wall (tx=1.6 != 1.0).
  double singleBestL = curL, singleBestE = bestE;
  for ( int step = -25; step <= 25; ++step )
  {
    const double candL = 8.4 + step * 0.2;
    if ( candL <= 1.0 ) continue;
    const double e = scoreBox( curTx, candL );
    if ( e < singleBestE ) { singleBestE = e; singleBestL = candL; }
  }
  assert( singleBestE > 0.5 );

  // Pass 1: Fix left end (curTx=1.6), sweep length to align right wall to 11.0.
  double bestL = singleBestL, bestTx = curTx;
  bestE = singleBestE;
  // Pass 2: Fix right end (bestTx + bestL), adjust length & curTx together to align left wall to 1.0.
  const double anchoredRight = bestTx + bestL;
  for ( int step = -25; step <= 25; ++step )
  {
    const double candL = std::max( 1.0, bestL + step * 0.2 );
    const double candTx = anchoredRight - candL;
    const double e = scoreBox( candTx, candL );
    if ( e < bestE ) { bestE = e; bestL = candL; bestTx = candTx; }
  }
  assert( bestE < 0.05 && std::abs( bestTx - 1.0 ) < 0.25 && std::abs( bestL - 10.0 ) < 0.25 );
  std::cout << "Simulated annealing helpers and two-end alternating PASS\n";
}
