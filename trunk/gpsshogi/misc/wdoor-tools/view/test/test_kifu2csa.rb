$:.unshift(File.expand_path(File.join(File.dirname(__FILE__), "..")))
require 'test/unit'
$KCODE = 'e'
require 'kifu2csa'

class TestKif < Test::Unit::TestCase
  @@here = File.expand_path(File.join(File.dirname(__FILE__)))

  def setup
    @ktc = Kifu2Csa.new
  end

  def test_2009oui7_kif
    kifu = File.open(File.join(@@here, "2009oui7.kif")) {|f| f.read}
    csa = @ktc.kifu_to_csa(kifu)
    answer = File.open(File.join(@@here, "2009oui7.csa")) {|f| f.read}
    assert_equal answer, csa+"\n"
  end

  def test_20090815asahi_11_kif
    kifu = File.open(File.join(@@here, "20090815asahi_11.kif")) {|f| f.read}
    csa = @ktc.kifu_to_csa(kifu)
    answer = File.open(File.join(@@here, "20090815asahi_11.csa")) {|f| f.read}
    assert_equal answer, csa+"\n"
  end

end
