/*
  $Id: config.cc,v 1.1 2003/04/11 05:48:56 shnsk Exp $
 */
#include <iostream>
#include <sstream>
#include "config.h"

using namespace std;

Config::Config( int argc , char *argv[] )
{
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

string
Config::getval( const string& key )
{
  cout << "The value for " << key << "?" << endl;
  cout << ">";
  cout.flush();

  string value;
  cin >> value;
  return value;
}

string
Config::get_string( const string& key )
{
  val_t::iterator cur = values.find( key );
  if( cur != values.end() )
    {
      return cur->second;
    }
  else
    {
      string value = getval( key );
      values[ key ] = value;
      return value;
    }
}

int
Config::get_int( const string& key )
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
      string value = getval( key );
      values[ key ] = value;
      int ret;
      std::istringstream( value ) >> ret;
      return ret;
    }
}


void
Config::put( const string& key , const string& value )
{
  values[ key ] = value;
}
