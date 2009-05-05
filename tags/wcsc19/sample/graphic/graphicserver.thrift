#!/usr/local/bin/thrift --gen cpp --gen rb

service ShogiGraphic
{
  /*
   * Return a png file name of a board represented by the usi.
   * The usi should be an url-esapced form.
   * For example, "gkgsnl_1r5b1_ppppppppp_9_9_9_PPPPPPPPP_1B5R1_LNSGKGSNL.b.-"
   * gives "lnsgkgsnl_1r5b1_ppppppppp_9_9_9_PPPPPPPPP_1B5R1_LNSGKGSNL.b.-.png".
   * The file name will be encoded and available for URL.
   */
  string usi2png(1: string usi)
}
