#include <iostream>
#include <Eigen/Dense>
#include "Tube.h"
#include "SmoothStepFunction.h"
#include "IndicatorFunction.h"
#include "CTRTypedefs.h"
#include "SystemState.h"
#include "Cannula.h"
#include "Utility.h"
#include "TaggedInterval.h"
#include "Kinematics.h"
#include <tuple>
#include "RungeKutta.h"
#include "CodeTimer.h"
#include <memory>
#include <algorithm>
#include <vector>
#include <fstream>
#include "TupleTransform.h"
#include <boost/mpl/vector.hpp>
#include <boost/mpl/vector_c.hpp>
#include <iomanip>
#include "Options.h"
#include "FunctionIntervals.h"
#include "BumpFunction.h"
#include <boost/io/ios_state.hpp>
#include <random>



struct LoadedConfiguration3
{
Eigen::Vector3d	PsiL;
Eigen::Vector3d	Beta;
Eigen::Vector3d   Ftip;
Eigen::Vector3d	Ttip;
};

struct LoadedConfiguration2
{
Eigen::Vector2d PsiL;
Eigen::Vector2d Beta;
Eigen::Vector3d Ftip;
Eigen::Vector3d Ttip;
};

struct LoadedConfiguration1
{
Eigen::Vector<double,1> PsiL;
Eigen::Vector<double,1> Beta;
Eigen::Vector3d Ftip;
Eigen::Vector3d Ttip;
};

void test_single_constant_curvature_tube()
{
    boost::io::ios_all_saver iosaver( std::cout );
    const char *msg = "*********************************************\n"
        "*    Testing accuracy of position integration for single constant curvature tube.               *\n"
        "*********************************************";
    std::cout << msg << std::endl;

    // transmission length
    double tL = 0.3;
    // length of curved section
    double arc_length = 0.05;
    // curvature of curved section, about +X
    double k = M_PI/2/0.05;

    typedef CTR::Tube< CTR::Functions::constant_fun< Eigen::Vector2d> >	T1_type;
    CTR::Functions::constant_fun< Eigen::Vector2d > k1_fun( k * Eigen::Vector2d(1,0) );
    T1_type T1 = CTR::make_annular_tube( tL+arc_length, tL, 1.111e-3, 0.86e-3, k1_fun, 50e9, 50e9 / 2.0 / 1.33 );

    auto cannula = std::make_tuple(T1);

    // create configuration such that the curved section starts at (0,0,0)
    LoadedConfiguration1 q;
    q.Beta << -tL;
    q.PsiL << 0.0;
    q.Ftip << 0.0, 0.0, 0.0;
    q.Ttip << 0.0, 0.0, 0.0;

    typedef CTR::DeclareOptions< CTR::Option::ComputeGeometry>::options	OType;

    Utility::CodeTimer ct;
    ct.start();
    CTR::KinRet< CTR::State<1, OType> >  ret, ret2;
    CTR::KinRetDense< CTR::State<1, OType> > ret_dense;

    int N_iter = 10000;
    for (int i = 0; i < N_iter; ++i)
    {
        ret = CTR::Kinematics( cannula, q, OType() );
    }
    ct.stop();
    // evaluate more accurate solution with more integration points
    ret2 = CTR::Kinematics( cannula, q, OType(), 200, 10.0 / 0.001 );

    // get dense output along rod
    ret_dense = CTR::Kinematics_with_dense_output( cannula, q, OType(), 50, 10.0/0.01);

    // attempt to print out positions along rod
    for (unsigned i = 0; i < ret_dense.dense_state_output.size(); i++)
    {
        auto out = ret_dense.dense_state_output[i];
        // this approach is copied from Kinematics::internal::return_impl_g
        Eigen::Vector3d pi = -Utility::quaternion_rotate( Utility::quaternion_conj( out.q ), out.p );
        std::cout << "p " << i << ": " << pi.transpose() << std::endl;
    }

    std::cout << "kinematics rate: " << double(N_iter) / ct.elapsed() << std::endl;
    std::cout << "y_final = " << std::endl << ret2.y_final << std::endl;

    using namespace Utility;
    // tip position and orientation
    std::cout << "CTR tip position:\t" << ret2.pTip.transpose() << std::endl;
    std::cout << "orientation: " << std::endl << quaternion_to_rotation_matrix( ret2.qTip ) << std::endl;

    // compute the analytical tip position for a constant curvature arc
    Eigen::Vector3d p_tip_ana(0, -(1-std::cos(arc_length*k))/k, std::sin(arc_length*k)/k);
    std::cout << "Expected tip position: " << p_tip_ana.transpose() << std::endl;
    std::cout << "Error: " << (ret2.pTip - p_tip_ana).transpose() << std::endl;
}

void test_kinematics_tl1()
{
    boost::io::ios_all_saver iosaver( std::cout );
    const char *msg = "*********************************************\n"
        "*    Testing accuracy of position integration for single constant curvature tube.               *\n"
        "*********************************************";
    std::cout << msg << std::endl;

    // transmission length
    double tL1 = 0.1211;   // inner
    double tL2 = 8.1e-3;   // outer

    // length of curved section
    double arc_length1 = 0.046;  // inner
    double arc_length2 = 0.045;  // outer

    // curvature of curved section, about +X
    double k1 = 38.8;   // inner
    double k2 = 8.7;    // outer


    typedef CTR::Tube< CTR::Functions::constant_fun< Eigen::Vector2d> >	T1_type;
    CTR::Functions::constant_fun< Eigen::Vector2d > k1_fun( k1 * Eigen::Vector2d::UnitX() );
    CTR::Functions::constant_fun< Eigen::Vector2d > k2_fun( k2 * Eigen::Vector2d::UnitX() );

    // inner
    T1_type T1 = CTR::make_annular_tube( tL1+arc_length1, tL1, 0.000508*2, 0, k1_fun, 81.97e9, 81.97e9 / 2.0 / 1.3 );
    // outer
    T1_type T2 = CTR::make_annular_tube( tL2+arc_length2, tL2, 0.001055*2, 0.00062*2, k2_fun, 210e9, 210e9 / 2.0 / 1.3 );

    auto cannula = std::make_tuple(T1, T2);

    // create configuration such that the curved section starts at (0,0,0)
    LoadedConfiguration2 q;
    q.Beta << -0.112, -tL2;
    q.PsiL << M_PI, 0.0;
    q.Ftip << 0.0, 0.0, 0.0;
    q.Ttip << 0.0, 0.0, 0.0;

    typedef CTR::DeclareOptions< CTR::Option::ComputeGeometry>::options	OType;

    Utility::CodeTimer ct;
    ct.start();
    CTR::KinRet< CTR::State<2, OType> >  ret, ret2;

    int N_iter = 10;
    for (int i = 0; i < N_iter; ++i)
    {
        ret = CTR::Kinematics( cannula, q, OType() );
    }
    ct.stop();
    // evaluate more accurate solution with more integration points
    ret2 = CTR::Kinematics( cannula, q, OType(), 200, 10.0 / 0.001 );

    using namespace Utility;
    // tip position and orientation
    std::cout << "CTR tip position:\t" << ret2.pTip.transpose() << std::endl;
    std::cout << "CTR tip orientation:\n" << std::endl << quaternion_to_rotation_matrix( ret2.qTip ) << std::endl;

}

void test_kinematics_with_loads2()
{
    boost::io::ios_all_saver iosaver( std::cout );
    const char *msg = "*********************************************\n"
        "*           Kinematics Tests                *\n"
        "*********************************************";
    std::cout << msg << std::endl;
    typedef CTR::Tube<CTR::Functions::constant_fun<Eigen::Vector2d>>	T_type;

    CTR::Functions::constant_fun< Eigen::Vector2d > k1_fun( 10 * Eigen::Vector2d::UnitX() );
    CTR::Functions::constant_fun< Eigen::Vector2d > k2_fun( 10 * Eigen::Vector2d::UnitX() );
    //    constant_fun< Vector<2>::type > k3_fun( 0 * Eigen::Vector2d::UnitX() );
    T_type T1 = CTR::make_annular_tube( 0.35, 0.3, 1.111e-3, 0.86e-3, k1_fun, 50e9, 50e9 / 2.0 / 1.33 );
    T_type T2 = CTR::make_annular_tube( 0.25, 0.2, 1.4789e-3, 1.21e-3, k2_fun, 50e9, 50e9 / 2.0 / 1.33 );
    //    T3_type T3 = make_annular_tube( 0.15, 0.1, 1.8398e-3, 1.5789e-3, k3_fun, 50e9, 50e9 / 2.0 / 1.33 );

    //    auto cannula = std::make_tuple( T1, T2 );
    auto cannula = std::make_tuple(T1, T2);

    LoadedConfiguration2 q;

    q.Beta << -0.25, -0.05;
    q.PsiL << 0.0, 0.0;
    q.Ftip << 0.0, -0.0, 0.0;
    q.Ttip << 0.0, 0.0, 0.0;

    // typedef CTR::DeclareOptions< Option::ComputeGeometry, Option::ComputeJacobian, Option::ExternalLoads, Option::ComputeCompliance >::options	OType;
    typedef CTR::DeclareOptions< CTR::Option::ComputeGeometry, CTR::Option::ExternalLoads>::options	OType;

    Utility::CodeTimer ct;
    ct.start();
    CTR::KinRet< CTR::State<2, OType> >	ret, ret2;

    int N_iter = 10000;
    for (int i = 0; i < N_iter; ++i) {
        ret = CTR::Kinematics( cannula, q, OType() );
    }
    ct.stop();
    ret2 = CTR::Kinematics( cannula, q, OType(), 200, 10.0 / 0.001 );

    std::cout << "position error: " << (ret.pTip - ret2.pTip).norm() << std::endl;
    std::cout << "quaternion mag error: " << ret.qTip.norm() - 1 << std::endl;
    std::cout << "quaternion angle err: " << Utility::quaternion_angle( Utility::quaternion_mult( Utility::quaternion_conj( ret.qTip ), ret2.qTip ) ) << std::endl;

    //Eigen::Matrix<double, 6, 6>	JJ = CTR::GetTipJacobianForTube1(ret2.y_final);
    std::cout << "kinematics rate: " << double(N_iter) / ct.elapsed() << std::endl;
    std::cout << "y_final = " << std::endl << ret2.y_final << std::endl;

    using namespace Utility;
    std::cout << "position: " << ret2.pTip.transpose() << std::endl;
    std::cout << "orientation: " << std::endl << quaternion_to_rotation_matrix( ret2.qTip ) << std::endl;
}

int main()
{
    // test_single_constant_curvature_tube();

    test_kinematics_tl1();
    test_single_constant_curvature_tube();
    test_kinematics_with_loads2();
}
