#include "lkf/upgraded/steps/step_07_joseph_covariance_correction.hpp"
#include "lkf/upgraded/detail/matrix3.hpp"
namespace kf::lkf::upgraded {
void correct_covariance(const Covariance& p, const Measurement& z, const KalmanGain& k, Covariance& o) {
    Mat3 K0{},K1{},Kt0{},Kt1{};
    for(int r=0;r<3;++r) for(int c=0;c<3;++c) {
        K0[3*r+c]=k.value[3*r+c];
        K1[3*r+c]=k.value[9+3*r+c];
    }

    const Mat3 IminusK0{
        1-K0[0],-K0[1],-K0[2],
        -K0[3],1-K0[4],-K0[5],
        -K0[6],-K0[7],1-K0[8]
    };

    const Mat3 Aleft=detail::multiply(detail::multiply(IminusK0,p.A),detail::transpose(IminusK0));
    const Mat3 Cleft=detail::multiply(detail::multiply(IminusK0,p.C),detail::transpose(IminusK0));
    const Mat3 Dleft=detail::multiply(detail::multiply(K1,p.A),detail::transpose(K1));

    const Mat3 KRKt=detail::multiply(detail::multiply(K0,z.R),detail::transpose(K0));
    const Mat3 KRKtCross=detail::multiply(detail::multiply(K0,z.R),detail::transpose(K1));
    const Mat3 KRKtD=detail::multiply(detail::multiply(K1,z.R),detail::transpose(K1));

    o.A=detail::add(Aleft,KRKt);
    o.C=detail::add(Cleft,KRKtCross);
    o.D=detail::add(Dleft,KRKtD);

    const Mat3 crossTerm=detail::multiply(detail::multiply(K1,p.C),detail::transpose(IminusK0));
    const Mat3 crossTranspose=detail::transpose(crossTerm);
    o.D=detail::add(o.D,detail::add(crossTerm,crossTranspose));
}
}
