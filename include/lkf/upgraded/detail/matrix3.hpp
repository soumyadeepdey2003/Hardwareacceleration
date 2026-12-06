#pragma once
#include "../lkf_upgraded_types.hpp"
#include <cmath>

namespace kf::lkf::upgraded::detail {

inline double& at(Mat3& M, int r, int c) { return M[3*r+c]; }
inline double at(const Mat3& M, int r, int c) { return M[3*r+c]; }

inline Mat3 add(const Mat3& A, const Mat3& B) {
    Mat3 C{};
    for (int i=0;i<9;++i) C[i]=A[i]+B[i];
    return C;
}

inline Mat3 subtract(const Mat3& A, const Mat3& B) {
    Mat3 C{};
    for (int i=0;i<9;++i) C[i]=A[i]-B[i];
    return C;
}

inline Mat3 multiply(const Mat3& A, const Mat3& B) {
    Mat3 C{};
    for (int r=0;r<3;++r)
        for (int c=0;c<3;++c)
            for (int k=0;k<3;++k)
                at(C,r,c) += at(A,r,k)*at(B,k,c);
    return C;
}

inline Mat3 transpose(const Mat3& A) {
    Mat3 T{};
    for (int r=0;r<3;++r)
        for (int c=0;c<3;++c)
            at(T,r,c)=at(A,c,r);
    return T;
}

inline bool inverse(const Mat3& M, Mat3& I) {
    const double a=M[0], b=M[1], c=M[2];
    const double d=M[3], e=M[4], f=M[5];
    const double g=M[6], h=M[7], i=M[8];

    const double A=e*i-f*h, B=c*h-b*i, C=b*f-c*e;
    const double D=f*g-d*i, E=a*i-c*g, F=c*d-a*f;
    const double G=d*h-e*g, H=b*g-a*h, J=a*e-b*d;
    const double det=a*A+b*D+c*G;

    if (!std::isfinite(det) || std::abs(det)<1e-14) return false;
    const double q=1.0/det;
    I={A*q,B*q,C*q,D*q,E*q,F*q,G*q,H*q,J*q};
    return true;
}

} // namespace kf::lkf::upgraded::detail
