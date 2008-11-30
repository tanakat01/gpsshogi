#!/usr/bin/ruby

require '../gen-rb/ShogiGraphic'
require 'thrift/transport/socket'
require 'thrift/protocol/tbinaryprotocol'

transport = Thrift::BufferedTransport.new(Thrift::Socket.new('localhost', 9090))
client    = ShogiGraphic::Client.new(Thrift::BinaryProtocol.new(transport))

transport.open
puts client.usi2png("lnsgkgsnl_1r5b1_ppppppppp_9_9_9_PPPPPPPPP_1B5R1_LNSGKGSNL.b.-")
transport.close
