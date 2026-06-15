

#pragma once
#include <math.h>

/* -----------------------------------------------------------------------
 * 2D Trilateration — algebraic (linear) least-squares approach
 *
 * Given 3 anchor positions and their distances to the tag, solve for the
 * tag's (x, y) position by subtracting the first range equation from the
 * other two, yielding a 2×2 linear system.
 *
 * Anchor positions must NOT be collinear (det ≈ 0 → returns false).
 * ----------------------------------------------------------------------- */

struct Position2D {
    float x;
    float y;
    float error; // RMS residual between measured and back-computed distances
};

/**
 * @param ax   Anchor X coordinates [NUM_ANCHORS]
 * @param ay   Anchor Y coordinates [NUM_ANCHORS]
 * @param d    Distances from each anchor to the tag [NUM_ANCHORS]
 * @param n    Number of anchors (≥ 3)
 * @param out  Result position
 * @return true on success, false if anchors are degenerate
 */
inline bool trilaterate2D(const float ax[], const float ay[],
                          const float d[], int n,
                          Position2D &out)
{
    // Build the 2×2 system from the first anchor as reference:
    //   2*(ax[i]-ax[0])*x + 2*(ay[i]-ay[0])*y
    //       = d[0]^2 - d[i]^2 - ax[0]^2 + ax[i]^2 - ay[0]^2 + ay[i]^2
    // Use the first two equations (i=1, i=2) for the baseline solution.
    float A11 = 2.0f * (ax[1] - ax[0]);
    float A12 = 2.0f * (ay[1] - ay[0]);
    float A21 = 2.0f * (ax[2] - ax[0]);
    float A22 = 2.0f * (ay[2] - ay[0]);

    float b1 = d[0]*d[0] - d[1]*d[1]
             - ax[0]*ax[0] + ax[1]*ax[1]
             - ay[0]*ay[0] + ay[1]*ay[1];

    float b2 = d[0]*d[0] - d[2]*d[2]
             - ax[0]*ax[0] + ax[2]*ax[2]
             - ay[0]*ay[0] + ay[2]*ay[2];

    float det = A11*A22 - A12*A21;
    if (fabsf(det) < 1e-6f) {
        return false; // anchors are collinear
    }

    out.x = (b1*A22 - b2*A12) / det;
    out.y = (A11*b2 - A21*b1) / det;

    // Compute RMS residual (rough accuracy estimate)
    float rms = 0.0f;
    for (int i = 0; i < n; i++) {
        float dx = out.x - ax[i];
        float dy = out.y - ay[i];
        float res = sqrtf(dx*dx + dy*dy) - d[i];
        rms += res * res;
    }
    out.error = sqrtf(rms / (float)n);

    return true;
}
