#include "pvVector.h"
#include <boost/foreach.hpp>
#include <iostream>

std::ostream& gpsshogi::operator<<(std::ostream& os, const PVVector& moves)
{
  os<< "PVVector" << std::endl;
  BOOST_FOREACH(osl::Move m, moves) {
    os << m << std::endl;
  }
  return os<<std::endl;
}
