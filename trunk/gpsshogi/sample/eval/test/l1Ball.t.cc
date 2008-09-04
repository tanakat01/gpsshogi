#include "l1Ball.h"
#include <cppunit/TestCase.h>
#include <cppunit/extensions/HelperMacros.h>
#include <iostream>
#include <fstream>

class L1BallTest : public CppUnit::TestFixture 
{
  CPPUNIT_TEST_SUITE(L1BallTest);
  CPPUNIT_TEST(testConstruct);
  CPPUNIT_TEST(testSolve);
  CPPUNIT_TEST(testSolveSMD);
  CPPUNIT_TEST_SUITE_END();
public:
  void testConstruct();
  void testSolve();
  void testSolveSMD();
};

CPPUNIT_TEST_SUITE_REGISTRATION(L1BallTest);
extern bool isShortTest;

using namespace gpsshogi;

/* ------------------------------------------------------------------------- */
int num_f = 10, num_e = 10;
double mean_abs_value = 0.5;
typedef std::valarray<double> valarray_t;
std::vector<valarray_t> x;
valarray_t y, w;

class L1BallLogreg : public L1Ball
{
public:
    void makeGradient(const valarray_t& w, valarray_t& gradient, double& error);
    void iterationHead(int i, const valarray_t& w, double prev_error);
};

void L1BallLogreg::makeGradient(const valarray_t& w, valarray_t& gradient, double& error)
{
    gradient.resize(w.size());
    gradient = 0.0;
    error = 0.0;

    for (int i=0; i<num_e; ++i)
	error += LogLoss::addGradient(w, x[i], y[i], gradient);
    error /= num_e;
}

void L1BallLogreg::iterationHead(int i, const valarray_t& w, double prev_error)
{
    if (! isShortTest)
	std::cerr << "iter " << i << " " << prev_error << "\n";
}
/* ------------------------------------------------------------------------- */

class L1BallSMDLogreg : public L1BallSMD
{
public:
    void makeGradient(const valarray_t& w, valarray_t& gradient, double& error,
		      const valarray_t& v, valarray_t& Hv);
    void iterationHead(int i, const valarray_t& w, double prev_error);
};

void L1BallSMDLogreg::makeGradient(const valarray_t& w, valarray_t& gradient, double& error,
				   const valarray_t& v, valarray_t& Hv)
{
    gradient.resize(w.size());
    gradient = 0.0;
    Hv.resize(w.size());
    Hv = 0.0;
    error = 0.0;

    for (int i=0; i<num_e; ++i)
	error += LogLoss::addGradient(w, x[i], y[i], gradient, v, Hv);
    error /= num_e;
}

void L1BallSMDLogreg::iterationHead(int i, const valarray_t& w, double prev_error)
{
    if (! isShortTest)
	std::cerr << "iter " << i << " " << prev_error << "\n";
}

/* ------------------------------------------------------------------------- */

void L1BallTest::testConstruct()
{
    L1BallLogreg solver;
}

void L1BallTest::testSolve()
{
    L1BallLogreg solver;
    x = std::vector<valarray_t>(num_e, valarray_t(num_f));
    y.resize(num_e);
    w.resize(num_f); w = 0.0;

    std::ifstream X("x.txt"), Y("y.txt");
    for (int i=0; i<num_e; ++i) {
	for (int j=0; j<num_f; ++j) {
	    X >> x[i][j];
	}
	Y >> y[i];
    }

    solver.setMeanAbsWeight(mean_abs_value);
    solver.setEta0(0.1);
    valarray_t w(num_f);
    w = 0.0;
    // solver.setFixWidth(true);
    solver.solve(w);
    CPPUNIT_ASSERT(solver.lastIteration() > 0);
    CPPUNIT_ASSERT(solver.lastError() < 0.1);
}

void L1BallTest::testSolveSMD()
{
    L1BallSMDLogreg solver;
    x = std::vector<valarray_t>(num_e, valarray_t(num_f));
    y.resize(num_e);
    w.resize(num_f); w = 0.0;

    std::ifstream X("x.txt"), Y("y.txt");
    for (int i=0; i<num_e; ++i) {
	for (int j=0; j<num_f; ++j) {
	    X >> x[i][j];
	}
	Y >> y[i];
    }

    solver.setMeanAbsWeight(mean_abs_value);
    solver.setEta0(0.1);
    valarray_t w(num_f);
    w = 0.0;
    solver.solve(w);
    CPPUNIT_ASSERT(solver.lastIteration() > 0);
    CPPUNIT_ASSERT(solver.lastError() < 0.1);
}

/* ------------------------------------------------------------------------- */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
