#include "lkf/upgraded/steps/step_02_covariance_prediction.hpp"
namespace kf::lkf::upgraded {
void predict_covariance(const Covariance& p, double dt, double sigma, Covariance& o) {
    o=p;
    const double t2=dt*dt;
    const double t3=t2*dt;
    const double t4=t2*t2;
    const double q=sigma*sigma;

    for(int r=0;r<3;++r) for(int c=0;c<3;++c) {
        const int n=3*r+c;
        o.A[n]=p.A[n]+dt*(p.C[n]+p.C[3*c+r])+t2*p.D[n];
        o.C[n]=p.C[n]+dt*p.D[n];
        o.D[n]=p.D[n];
    }

    const double qpp=q*t4*0.25;
    const double qpv=q*t3*0.5;
    const double qvv=q*t2;
    for(int i=0;i<3;++i) {
        o.A[3*i+i]+=qpp;
        o.C[3*i+i]+=qpv;
        o.D[3*i+i]+=qvv;
    }
}
}
