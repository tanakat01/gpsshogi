/* pvFile.t.cc
 */
#include "pvFile.h"

#include <cppunit/TestCase.h>
#include <cppunit/extensions/HelperMacros.h>

class PvFileTest : public CppUnit::TestFixture 
{
  CPPUNIT_TEST_SUITE(PvFileTest);
  CPPUNIT_TEST(testConstruct);
  CPPUNIT_TEST(testRW);
  CPPUNIT_TEST_SUITE_END();
public:
  void testConstruct();
  void testRW();
};

CPPUNIT_TEST_SUITE_REGISTRATION(PvFileTest);

using namespace gpsshogi;
using namespace osl;

void PvFileTest::testConstruct()
{
  {
    gpsshogi::PVFileWriter pw("pvFile-test.gz");
  }
  {
    gpsshogi::PVFileReader pr("pvFile-test.gz");
  }
}

void PvFileTest::testRW()
{
  MoveVector pv;
  pv.push_back(Move(Position(7,7),Position(7,6),PAWN,PTYPE_EMPTY,false,BLACK));
  pv.push_back(Move(Position(3,3),Position(3,4),PAWN,PTYPE_EMPTY,false,WHITE));
  {
    gpsshogi::PVFileWriter pw("pvFile-test.gz");
  }
  {
    int c = gpsshogi::PVFileReader::countPosition("pvFile-test.gz");
    CPPUNIT_ASSERT_EQUAL(0, c);
  }
  {
    gpsshogi::PVFileWriter pw("pvFile-test.gz");
    pw.newPosition(3, 4);
    pw.addPv(pv);
  }
  {
    gpsshogi::PVFileReader pr("pvFile-test.gz");
    int r, p;
    pr.newPosition(r, p);
    CPPUNIT_ASSERT_EQUAL(3, r);
    CPPUNIT_ASSERT_EQUAL(4, p);

    MoveVector pv2;
    pr.readPv(pv2);
    CPPUNIT_ASSERT_EQUAL(pv.size(), pv2.size());
    CPPUNIT_ASSERT(std::equal(pv.begin(), pv.end(), pv2.begin()));
  }
  {
    int c = gpsshogi::PVFileReader::countPosition("pvFile-test.gz");
    CPPUNIT_ASSERT_EQUAL(1, c);
  }
}

/* ------------------------------------------------------------------------- */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
