/**
 * @file normal_estimation.cpp
 * @brief PCA-based surface normal estimation.
 * 
 * For each point, fits a plane to its k nearest neighbors using
 * eigendecomposition of the covariance matrix. The normal is the
 * eigenvector with the smallest eigenvalue.
 */
#include "normal_estimation.h"
#include <cmath>
#include <array>

#ifdef USE_OPENMP
#include <omp.h>
#endif

namespace pcl {

// Simple 3x3 symmetric eigendecomposition via Jacobi iteration
// Returns eigenvalues in ascending order, eigenvectors as columns
static void eigen_3x3_symmetric(
    const double cov[3][3],
    double eigenvalues[3],
    double eigenvectors[3][3]) {
    
    // Copy covariance matrix
    double a[3][3];
    double v[3][3] = {{1,0,0},{0,1,0},{0,0,1}};
    for (int i = 0; i < 3; i++)
        for (int j = 0; j < 3; j++)
            a[i][j] = cov[i][j];
    
    // Jacobi iteration (sufficient for 3x3)
    for (int sweep = 0; sweep < 50; sweep++) {
        double off_diag = std::abs(a[0][1]) + std::abs(a[0][2]) + std::abs(a[1][2]);
        if (off_diag < 1e-12) break;
        
        for (int p = 0; p < 2; p++) {
            for (int q = p + 1; q < 3; q++) {
                if (std::abs(a[p][q]) < 1e-15) continue;
                
                double theta = 0.5 * std::atan2(2 * a[p][q], a[q][q] - a[p][p]);
                double c = std::cos(theta);
                double s = std::sin(theta);
                
                // Rotate
                double app = c*c*a[p][p] - 2*s*c*a[p][q] + s*s*a[q][q];
                double aqq = s*s*a[p][p] + 2*s*c*a[p][q] + c*c*a[q][q];
                
                a[p][q] = 0;
                a[q][p] = 0;
                a[p][p] = app;
                a[q][q] = aqq;
                
                for (int r = 0; r < 3; r++) {
                    if (r == p || r == q) continue;
                    double arp = c*a[r][p] - s*a[r][q];
                    double arq = s*a[r][p] + c*a[r][q];
                    a[r][p] = a[p][r] = arp;
                    a[r][q] = a[q][r] = arq;
                }
                
                for (int r = 0; r < 3; r++) {
                    double vrp = c*v[r][p] - s*v[r][q];
                    double vrq = s*v[r][p] + c*v[r][q];
                    v[r][p] = vrp;
                    v[r][q] = vrq;
                }
            }
        }
    }
    
    // Sort by eigenvalue (ascending)
    int idx[3] = {0, 1, 2};
    if (a[idx[0]][idx[0]] > a[idx[1]][idx[1]]) std::swap(idx[0], idx[1]);
    if (a[idx[1]][idx[1]] > a[idx[2]][idx[2]]) std::swap(idx[1], idx[2]);
    if (a[idx[0]][idx[0]] > a[idx[1]][idx[1]]) std::swap(idx[0], idx[1]);
    
    for (int i = 0; i < 3; i++) {
        eigenvalues[i] = a[idx[i]][idx[i]];
        for (int j = 0; j < 3; j++) {
            eigenvectors[j][i] = v[j][idx[i]];
        }
    }
}

void estimate_normals(PointCloud& cloud, const NormalEstimationConfig& config) {
    if (cloud.size() < 3) return;
    
    KDTree tree;
    tree.build(cloud);
    
    auto& pts = cloud.points();
    
    #ifdef USE_OPENMP
    #pragma omp parallel for schedule(dynamic, 256)
    #endif
    for (size_t i = 0; i < pts.size(); ++i) {
        auto neighbors = tree.knn_search(pts[i], config.k_neighbors + 1);
        
        if (neighbors.size() < 3) continue;
        
        // Compute centroid of neighborhood
        double cx = 0, cy = 0, cz = 0;
        for (const auto& nb : neighbors) {
            cx += pts[nb.index].x;
            cy += pts[nb.index].y;
            cz += pts[nb.index].z;
        }
        double inv_n = 1.0 / neighbors.size();
        cx *= inv_n; cy *= inv_n; cz *= inv_n;
        
        // Compute covariance matrix
        double cov[3][3] = {};
        for (const auto& nb : neighbors) {
            double dx = pts[nb.index].x - cx;
            double dy = pts[nb.index].y - cy;
            double dz = pts[nb.index].z - cz;
            cov[0][0] += dx * dx;
            cov[0][1] += dx * dy;
            cov[0][2] += dx * dz;
            cov[1][1] += dy * dy;
            cov[1][2] += dy * dz;
            cov[2][2] += dz * dz;
        }
        cov[1][0] = cov[0][1];
        cov[2][0] = cov[0][2];
        cov[2][1] = cov[1][2];
        
        // Eigendecomposition - normal is eigenvector of smallest eigenvalue
        double eigenvalues[3];
        double eigenvectors[3][3];
        eigen_3x3_symmetric(cov, eigenvalues, eigenvectors);
        
        float nx = static_cast<float>(eigenvectors[0][0]);
        float ny = static_cast<float>(eigenvectors[1][0]);
        float nz = static_cast<float>(eigenvectors[2][0]);
        
        // Orient normal to point "upward" (positive Z) 
        if (config.orient_normals && nz < 0) {
            nx = -nx; ny = -ny; nz = -nz;
        }
        
        pts[i].nx = nx;
        pts[i].ny = ny;
        pts[i].nz = nz;
    }
}

} // namespace pcl
