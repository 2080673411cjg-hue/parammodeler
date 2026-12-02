#ifndef PARAMMODELER_FIT_METRICS_H
#define PARAMMODELER_FIT_METRICS_H

#include "meshdata.h"
#include <QMatrix4x4>
#include <Eigen/Geometry>
#include <unsupported/Eigen/BVH>
#include <algorithm>
#include <array>
#include <cmath>
#include <deque>
#include <limits>
#include <map>
#include <vector>

namespace ParamModelerFit
{
struct Triangle
{
  Eigen::Vector3d a, b, c;
};

inline Eigen::AlignedBox3d bounding_box( const Triangle &triangle )
{
  Eigen::AlignedBox3d box;
  box.extend( triangle.a );
  box.extend( triangle.b );
  box.extend( triangle.c );
  return box;
}

inline double segmentSquaredDistance( const Eigen::Vector3d &p, const Eigen::Vector3d &a,
                                      const Eigen::Vector3d &b )
{
  const Eigen::Vector3d edge = b - a;
  const double lengthSquared = edge.squaredNorm();
  const double t = lengthSquared > 0.0 ? std::clamp( ( p - a ).dot( edge ) / lengthSquared, 0.0, 1.0 ) : 0.0;
  return ( p - a - t * edge ).squaredNorm();
}

inline double triangleSquaredDistance( const Eigen::Vector3d &p, const Triangle &triangle )
{
  const Eigen::Vector3d ab = triangle.b - triangle.a;
  const Eigen::Vector3d ac = triangle.c - triangle.a;
  const Eigen::Vector3d ap = p - triangle.a;
  const Eigen::Vector3d normal = ab.cross( ac );
  const double areaSquared = normal.squaredNorm();
  if ( areaSquared > 0.0 )
  {
    const double v = ( ac.squaredNorm() * ap.dot( ab ) - ab.dot( ac ) * ap.dot( ac ) ) / areaSquared;
    const double w = ( ab.squaredNorm() * ap.dot( ac ) - ab.dot( ac ) * ap.dot( ab ) ) / areaSquared;
    if ( v >= 0.0 && w >= 0.0 && v + w <= 1.0 )
      return std::pow( ap.dot( normal ), 2 ) / areaSquared;
  }
  return std::min( { segmentSquaredDistance( p, triangle.a, triangle.b ),
                     segmentSquaredDistance( p, triangle.b, triangle.c ),
                     segmentSquaredDistance( p, triangle.c, triangle.a ) } );
}

struct PointQuery
{
  using Scalar = double;
  Eigen::Vector3d point;
  double minimumOnVolume( const Eigen::AlignedBox3d &box ) { return box.squaredExteriorDistance( point ); }
  double minimumOnObject( const Triangle &triangle ) { return triangleSquaredDistance( point, triangle ); }
};

struct Metrics
{
  int count = 0;
  double rmse = 0.0;
  double p95 = 0.0;
  int surfaceCount = 0;
  int outsideCount = 0;
  int insideCount = 0;
  bool solidAvailable = false;
  double percentage( int number ) const { return count ? 100.0 * number / count : 0.0; }
};

// MeshData duplicates vertices per face. Weld them and split T-junction edges
// for the closure check, without changing the rendering mesh or its triangles.
// Peeling open patches removes the tower's internal, open eave annulus while
// preserving its closed exterior. A genuinely open shell cannot give inside/outside.
inline bool closedShell( std::vector<Triangle> &triangles )
{
  using Edge = std::pair<int, int>;
  Eigen::AlignedBox3d bounds;
  for ( const auto &triangle : triangles )
    for ( const auto &v : { triangle.a, triangle.b, triangle.c } ) bounds.extend( v );
  const double epsilon = std::max( bounds.diagonal().norm() * 5e-7, 1e-9 );
  if ( ( bounds.sizes().array() <= epsilon ).any() ) return false;
  std::map<std::array<long long, 3>, int> vertexIds;
  std::vector<Eigen::Vector3d> vertices;
  auto vertexId = [&]( const Eigen::Vector3d &v ) {
    std::array<long long, 3> key;
    for ( int axis = 0; axis < 3; ++axis ) key[axis] = std::llround( ( v[axis] - bounds.min()[axis] ) / epsilon );
    const auto inserted = vertexIds.emplace( key, static_cast<int>( vertices.size() ) );
    if ( inserted.second ) vertices.push_back( v );
    return inserted.first->second;
  };
  auto edge = []( int a, int b ) { return Edge( std::min( a, b ), std::max( a, b ) ); };
  std::vector<std::array<int, 3>> faces;
  std::vector<Triangle> usable;
  std::map<Edge, int> counts;
  for ( const auto &triangle : triangles )
  {
    const std::array<int, 3> ids { vertexId( triangle.a ), vertexId( triangle.b ), vertexId( triangle.c ) };
    if ( ids[0] == ids[1] || ids[1] == ids[2] || ids[2] == ids[0] ||
         ( triangle.b - triangle.a ).cross( triangle.c - triangle.a ).squaredNorm() <= std::pow( epsilon, 4 ) ) continue;
    faces.push_back( ids );
    usable.push_back( triangle );
    for ( int i = 0; i < 3; ++i ) ++counts[edge( ids[i], ids[( i + 1 ) % 3] )];
  }
  std::vector<std::vector<Edge>> faceEdges( faces.size() );
  std::map<Edge, std::vector<int>> owners;
  for ( int face = 0; face < static_cast<int>( faces.size() ); ++face )
    for ( int i = 0; i < 3; ++i )
    {
      const int a = faces[face][i], b = faces[face][( i + 1 ) % 3];
      std::vector<std::pair<double, int>> cuts { { 0, a }, { 1, b } };
      if ( counts[edge( a, b )] != 2 )
      {
        const Eigen::Vector3d direction = vertices[b] - vertices[a];
        const double lengthSquared = direction.squaredNorm();
        for ( int v = 0; v < static_cast<int>( vertices.size() ); ++v )
        {
          if ( v == a || v == b ) continue;
          const double t = ( vertices[v] - vertices[a] ).dot( direction ) / lengthSquared;
          if ( t > 0 && t < 1 && ( vertices[v] - vertices[a] - t * direction ).norm() <= epsilon )
            cuts.emplace_back( t, v );
        }
      }
      std::sort( cuts.begin(), cuts.end() );
      for ( int part = 1; part < static_cast<int>( cuts.size() ); ++part )
      {
        const Edge segment = edge( cuts[part - 1].second, cuts[part].second );
        faceEdges[face].push_back( segment );
        owners[segment].push_back( face );
      }
    }
  counts.clear();
  std::deque<int> pending;
  for ( const auto &item : owners )
  {
    counts[item.first] = static_cast<int>( item.second.size() );
    if ( item.second.size() == 1 ) pending.push_back( item.second.front() );
  }
  std::vector<bool> active( faces.size(), true );
  while ( !pending.empty() )
  {
    const int face = pending.front(); pending.pop_front();
    if ( !active[face] ) continue;
    active[face] = false;
    for ( const Edge &segment : faceEdges[face] )
      if ( --counts[segment] == 1 )
        for ( const int other : owners[segment] )
          if ( active[other] ) pending.push_back( other );
  }
  for ( const auto &item : counts ) if ( item.second != 0 && item.second != 2 ) return false;
  std::vector<Triangle> shell;
  for ( int i = 0; i < static_cast<int>( active.size() ); ++i ) if ( active[i] ) shell.push_back( usable[i] );
  if ( shell.empty() ) return false;
  triangles.swap( shell );
  return true;
}

struct RayQuery
{
  Eigen::Vector3d origin, direction;
  std::vector<double> hits;
  double maxDistance = std::numeric_limits<double>::infinity();
  bool firstHitOnly = false;
  bool hit = false;
  bool intersectVolume( const Eigen::AlignedBox3d &box )
  {
    double nearT = 0, farT = maxDistance;
    for ( int axis = 0; axis < 3; ++axis )
    {
      if ( direction[axis] == 0 )
      {
        if ( origin[axis] < box.min()[axis] || origin[axis] > box.max()[axis] ) return false;
        continue;
      }
      const double a = ( box.min()[axis] - origin[axis] ) / direction[axis];
      const double b = ( box.max()[axis] - origin[axis] ) / direction[axis];
      nearT = std::max( nearT, std::min( a, b ) );
      farT = std::min( farT, std::max( a, b ) );
    }
    return farT >= nearT;
  }
  bool intersectObject( const Triangle &triangle )
  {
    const Eigen::Vector3d ab = triangle.b - triangle.a, ac = triangle.c - triangle.a;
    const Eigen::Vector3d cross = direction.cross( ac );
    const double determinant = ab.dot( cross );
    if ( std::abs( determinant ) <= 1e-12 * ab.norm() * ac.norm() ) return false;
    const Eigen::Vector3d offset = origin - triangle.a;
    const double u = offset.dot( cross ) / determinant;
    const Eigen::Vector3d q = offset.cross( ab );
    const double v = direction.dot( q ) / determinant;
    const double t = ac.dot( q ) / determinant;
    if ( u < -1e-10 || v < -1e-10 || u + v > 1 + 1e-10 || !( t > 0 && t < maxDistance ) ) return false;
    if ( firstHitOnly )
    {
      hit = true;
      return true;
    }
    hits.push_back( t );
    return false;
  }
};

inline bool inside( const Eigen::KdBVH<double, 3, Triangle> &tree, const Eigen::Vector3d &point,
                    const Eigen::AlignedBox3d &bounds )
{
  if ( !bounds.contains( point ) ) return false;
  const std::array<Eigen::Vector3d, 3> directions { Eigen::Vector3d( 1, .371, .529 ).normalized(),
    Eigen::Vector3d( -.419, 1, .613 ).normalized(), Eigen::Vector3d( .283, -.457, 1 ).normalized() };
  const double epsilon = std::max( bounds.diagonal().norm() * 1e-8, 1e-10 );
  int votes = 0;
  for ( int ray = 0; ray < 3; ++ray )
  {
    RayQuery query { point, directions[ray], {} };
    Eigen::BVIntersect( tree, query );
    std::sort( query.hits.begin(), query.hits.end() );
    int crossings = 0;
    double previous = -std::numeric_limits<double>::infinity();
    for ( const double t : query.hits )
      if ( t - previous > epsilon ) { ++crossings; previous = t; }
    votes += crossings % 2;
    if ( ray == 1 && ( votes == 0 || votes == 2 ) ) return votes == 2;
  }
  return votes >= 2;
}

inline Eigen::Vector3d vector( const QVector3D &point )
{
  return Eigen::Vector3d( point.x(), point.y(), point.z() );
}

constexpr int kGradientBucketCount = 8;

inline int distanceGradientBucket( double distance, double tolerance )
{
  if ( !std::isfinite( distance ) || !( tolerance > 0.0 ) || !std::isfinite( tolerance ) )
    return 0;
  // Map [0, 2 * tolerance] across 8 gradient stops:
  // buckets 0..3 are within tolerance (<= tolerance),
  // buckets 4..7 are outside tolerance (> tolerance).
  if ( distance <= tolerance )
  {
    const double ratio = std::clamp( distance / tolerance, 0.0, 1.0 );
    return std::min( 3, static_cast<int>( std::floor( ratio * 4.0 ) ) );
  }
  const double excessRatio = std::clamp( ( distance - tolerance ) / tolerance, 0.0, 1.0 );
  return 4 + std::min( 3, static_cast<int>( std::floor( excessRatio * 4.0 ) ) );
}

inline Metrics evaluate( const MeshData &mesh, const QVector<QVector3D> &points,
                         const QMatrix4x4 &modelToWorld, double tolerance = -1.0,
                         const QVector<QVector3D> &displayPoints = {},
                         QVector<bool> *displayFit = nullptr,
                         QVector<int> *displayBuckets = nullptr )
{
  Metrics result;
  if ( displayFit ) displayFit->clear();
  if ( displayBuckets ) displayBuckets->clear();
  if ( mesh.isEmpty() || points.isEmpty() )
    return result;

  std::vector<Triangle> triangles;
  triangles.reserve( mesh.indices.size() / 3 );
  for ( int i = 0; i + 2 < mesh.indices.size(); i += 3 )
  {
    const Triangle triangle { vector( mesh.vertices[mesh.indices[i]] ),
                              vector( mesh.vertices[mesh.indices[i + 1]] ),
                              vector( mesh.vertices[mesh.indices[i + 2]] ) };
    if ( triangle.a.allFinite() && triangle.b.allFinite() && triangle.c.allFinite() )
      triangles.push_back( triangle );
  }
  if ( triangles.empty() )
    return result;

  // Three-argument callers retain the original unsigned-distance evaluation.
  if ( tolerance >= 0 && std::isfinite( tolerance ) ) result.solidAvailable = closedShell( triangles );
  Eigen::AlignedBox3d bounds;
  for ( auto &triangle : triangles )
  {
    for ( Eigen::Vector3d *v : { &triangle.a, &triangle.b, &triangle.c } )
    {
      *v = vector( modelToWorld.map( QVector3D( v->x(), v->y(), v->z() ) ) );
      bounds.extend( *v );
    }
  }

  // Eigen's BVH avoids testing every cloud point against every mesh triangle.
  const Eigen::KdBVH<double, 3, Triangle> tree( triangles.begin(), triangles.end() );
  const double toleranceSquared = tolerance * tolerance;
  if ( ( displayFit || displayBuckets ) && tolerance >= 0 && std::isfinite( tolerance ) )
  {
    if ( displayBuckets )
    {
      if ( displayFit ) displayFit->reserve( displayPoints.size() );
      displayBuckets->reserve( displayPoints.size() );
      for ( const QVector3D &point : displayPoints )
      {
        PointQuery query { vector( point ) };
        if ( query.point.allFinite() )
        {
          const double squared = Eigen::BVMinimize( tree, query );
          const double dist = std::sqrt( std::max( 0.0, squared ) );
          if ( displayFit ) displayFit->append( squared <= toleranceSquared );
          displayBuckets->append( distanceGradientBucket( dist, tolerance ) );
        }
        else
        {
          if ( displayFit ) displayFit->append( false );
          displayBuckets->append( kGradientBucketCount - 1 );
        }
      }
    }
    else if ( displayFit )
    {
      // Color only needs a yes/no answer when gradient buckets are not requested.
      struct SurfaceQuery
      {
        Eigen::Vector3d point;
        double limit;
        bool matched = false;
        bool intersectVolume( const Eigen::AlignedBox3d &box ) const { return box.squaredExteriorDistance( point ) <= limit; }
        bool intersectObject( const Triangle &triangle ) { return matched = triangleSquaredDistance( point, triangle ) <= limit; }
      };
      displayFit->reserve( displayPoints.size() );
      for ( const QVector3D &point : displayPoints )
      {
        SurfaceQuery query { vector( point ), toleranceSquared };
        if ( query.point.allFinite() ) Eigen::BVIntersect( tree, query );
        displayFit->append( query.matched );
      }
    }
  }
  std::vector<double> distances;
  distances.reserve( points.size() );
  double sumSquared = 0.0;
  for ( const QVector3D &point : points )
  {
    PointQuery query { vector( point ) };
    if ( !query.point.allFinite() )
      continue;
    const double squared = Eigen::BVMinimize( tree, query );
    sumSquared += squared;
    distances.push_back( std::sqrt( squared ) );
    if ( tolerance >= 0 && squared <= toleranceSquared ) ++result.surfaceCount;
    else if ( result.solidAvailable )
    {
      if ( inside( tree, query.point, bounds ) ) ++result.insideCount;
      else ++result.outsideCount;
    }
  }
  result.count = static_cast<int>( distances.size() );
  if ( result.count )
  {
    result.rmse = std::sqrt( sumSquared / result.count );
    const int index = static_cast<int>( std::ceil( result.count * 0.95 ) ) - 1;
    std::nth_element( distances.begin(), distances.begin() + index, distances.end() );
    result.p95 = distances[index];
  }
  return result;
}

// Freeze geometry, pose and the point sample; only a tolerance change needs
// another evaluation of the initial model.
class Baseline
{
public:
  Baseline( const MeshData &mesh, const QVector<QVector3D> &points, const QMatrix4x4 &pose )
    : m_mesh( mesh ), m_points( points ), m_pose( pose ) {}

  const Metrics &metrics( double tolerance )
  {
    if ( tolerance != m_tolerance )
    {
      m_metrics = evaluate( m_mesh, m_points, m_pose, tolerance );
      m_tolerance = tolerance;
    }
    return m_metrics;
  }

private:
  MeshData m_mesh;
  QVector<QVector3D> m_points;
  QMatrix4x4 m_pose;
  Metrics m_metrics;
  double m_tolerance = std::numeric_limits<double>::quiet_NaN();
};

enum class AnnealingObjective
{
  MinimizeRmse,
  MaximizeSurfaceFit,
  HybridRmseAndFit
};

enum class AnnealingFixedMode
{
  KeepLowerEndFixed = 0,
  KeepUpperEndFixed = 1,
  KeepCenterFixed = 2,
  AutoBestEnd = 3,
  AlternateBothEnds = 4
};

inline bool computeAxialQuantiles( const QVector<QVector3D> &points, const QVector3D &unitAxis,
                                   double &outLow, double &outHigh )
{
  if ( unitAxis.lengthSquared() < 1e-8f )
    return false;
  std::vector<double> proj;
  proj.reserve( points.size() );
  for ( const QVector3D &p : points )
  {
    if ( std::isfinite( p.x() ) && std::isfinite( p.y() ) && std::isfinite( p.z() ) )
      proj.push_back( static_cast<double>( QVector3D::dotProduct( p, unitAxis ) ) );
  }
  if ( proj.size() < 4 )
    return false;
  std::sort( proj.begin(), proj.end() );
  const size_t n = proj.size();
  const size_t loIdx = std::min( n - 1, static_cast<size_t>( std::floor( 0.005 * static_cast<double>( n - 1 ) ) ) );
  const size_t hiIdx = std::min( n - 1, static_cast<size_t>( std::ceil( 0.995 * static_cast<double>( n - 1 ) ) ) );
  outLow = proj[loIdx];
  outHigh = proj[hiIdx];
  return true;
}

inline double axialOverhangPenalty( double modelOriginProj, double modelSpan,
                                    double cloudLow, double cloudHigh, double tolerance )
{
  const double safeTol = std::max( 1e-4, std::isfinite( tolerance ) && tolerance > 0.0 ? tolerance : 0.10 );
  const double deadzone = 0.5 * safeTol;
  const double overLow = std::max( 0.0, cloudLow - modelOriginProj - deadzone );
  const double overHigh = std::max( 0.0, ( modelOriginProj + modelSpan ) - cloudHigh - deadzone );
  return 0.20 * ( overLow + overHigh ) / safeTol;
}

inline double annealingEnergy( const Metrics &m, double tolerance, AnnealingObjective objective )
{
  if ( m.count <= 0 || !std::isfinite( m.rmse ) )
    return 1e9;
  const double safeTol = std::max( 1e-4, std::isfinite( tolerance ) && tolerance > 0.0 ? tolerance : 0.10 );
  const double missRatio = 1.0 - ( m.percentage( m.surfaceCount ) / 100.0 );
  const double rmseNorm = m.rmse / safeTol;
  const double p95Norm = std::isfinite( m.p95 ) ? ( m.p95 / safeTol ) : rmseNorm;
  // Penalize interior points slightly when solid closure is available so the model does not shrink inside the point cloud.
  const double insidePenalty = m.solidAvailable ? 0.10 * ( m.percentage( m.insideCount ) / 100.0 ) : 0.0;
  switch ( objective )
  {
    case AnnealingObjective::MinimizeRmse:
      return 0.80 * rmseNorm + 0.20 * p95Norm;
    case AnnealingObjective::MaximizeSurfaceFit:
      return missRatio + 0.08 * rmseNorm + insidePenalty;
    case AnnealingObjective::HybridRmseAndFit:
    default:
      return 0.50 * rmseNorm + 0.15 * p95Norm + 0.35 * missRatio + insidePenalty;
  }
}

inline double quantizeAnnealingValue( double value, double minVal, double maxVal, double unit )
{
  const double clamped = std::clamp( value, minVal, maxVal );
  if ( !( unit > 0.0 ) || !std::isfinite( unit ) )
    return clamped;
  return std::clamp( std::round( clamped / unit ) * unit, minVal, maxVal );
}

// Fast Simulated Annealing (Cauchy-Lorentz) step perturbation bounded to [-radius, +radius]
inline double cauchyAnnealingDelta( double u01, double temperatureRatio, double radius )
{
  const double clampedU = std::clamp( u01, 1e-4, 1.0 - 1e-4 );
  const double sign = clampedU >= 0.5 ? 1.0 : -1.0;
  const double t = std::max( 0.02, temperatureRatio );
  const double raw = sign * t * ( std::pow( 1.0 + 1.0 / t, std::abs( 2.0 * clampedU - 1.0 ) ) - 1.0 );
  return std::clamp( raw, -1.0, 1.0 ) * radius;
}
}

#endif
