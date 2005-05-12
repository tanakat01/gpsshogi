/*
  $Id: config.cc,v 1.7 2004/05/09 10:14:46 kaneko Exp $
 */
#include <iostream>
#include <fstream>
#include <sstream>
#include "config.h"

using namespace std;

Config::Config( int argc , char *argv[] )
{
  rcfilename = string( argv[ 0 ] );
  rcfilename += "rc";

  std::ifstream rcfile( rcfilename.c_str() );
  string key , val;
  while (rcfile >> key >> val)
    {
      if( key[ 0 ] == ';' ){ continue; }
      put( key , val );
    }
  
  for( int index = 1 ; index < argc ; ++index )
    {
      if( argv[ index ][ 0 ] != '-' )
	{
	  cerr << "not an option? skipping:\t" << argv[ index ] << endl;
	  continue;
	}
      string key( argv[ index ] + 1 );
      ++index;
      if( index == argc )
	{
	  cerr << "option without argument?" << endl;
	  break;
	}
      string val( argv[ index ] );

      put( key , val );
    }
}

Config::~Config()
{
  std::ofstream rcfile( rcfilename.c_str() );

  for( val_t::iterator cur = values.begin() ;
       cur != values.end() ; ++cur )
    {
      rcfile << cur->first << "\t" << cur->second << std::endl;
    }
  rcfile.close();
}

string
Config::getval( string const& key )
{
  cout << "The value for " << key << "?" << endl;
  cout << ">";
  cout.flush();

  string value;
  cin >> value;
  return value;
}

std::string
Config::get_string( const string& key , string const& defaultValue )
{
  val_t::iterator cur = values.find( key );
  if( cur != values.end() )
    {
      return cur->second;
    }
  else
    {
      return defaultValue;
#if 0
      string value = getval( key );
      values[ key ] = value;
      return value;
#endif
    }
}

int
Config::get_int( const string& key , int defaultValue )
{
  val_t::iterator cur = values.find( key );
  if( cur != values.end() )
    {
      int ret;
      std::istringstream( cur->second ) >> ret;
      return ret;
    }
  else
    {
      return defaultValue;
#if 0
      string value = getval( key );
      values[ key ] = value;
      int ret;
      std::istringstream( value ) >> ret;
      return ret;
#endif
    }
}


void
Config::put( const string& key , const string& value )
{
  values[ key ] = value;
}
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
