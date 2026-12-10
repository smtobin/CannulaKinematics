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
    double k = 10;

    typedef CTR::Tube< CTR::Functions::constant_fun< Eigen::Vector2d> >	T1_type;
    CTR::Functions::constant_fun< Eigen::Vector2d > k1_fun( k * Eigen::Vector2d::UnitX() );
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
    // std::cout << "orientation: " << std::endl << quaternion_to_rotation_matrix( ret2.qTip ) << std::endl;

    // compute the analytical tip position for a constant curvature arc
    Eigen::Vector3d p_tip_ana(0, -(1-std::cos(arc_length*k))/k, std::sin(arc_length*k)/k);
    std::cout << "Expected tip position: " << p_tip_ana.transpose() << std::endl;
    std::cout << "Error: " << (ret2.pTip - p_tip_ana).transpose() << std::endl;
}

int main()
{
    test_single_constant_curvature_tube();
}
