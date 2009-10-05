$:.unshift(File.expand_path(File.join(File.dirname(__FILE__), "..")))
require 'test/unit'
require 'download_manager'

class TestDownloadManager < Test::Unit::TestCase
  def test_black1
    dm = DownloadManager.new "http://this.site.is.not.allowed/1.csa"
    assert !dm.white_listed?
  end

  def test_black2
    dm = DownloadManager.new "ftp://gps.tanaka.ecc.u-tokyo.ac.jp/shogi/hoge.csa"
    assert !dm.white_listed?
  end

  def test_gps_tanaka
    dm = DownloadManager.new "http://gps.tanaka.ecc.u-tokyo.ac.jp/shogi/hoge.csa"
    assert dm.white_listed?
  end

  def test_is_csa
    dm = DownloadManager.new "http://gps.tanaka.ecc.u-tokyo.ac.jp/shogi/hoge.csa"
    assert dm.is_csa?
    assert !dm.is_kifu?
  end

  def test_is_kifu
    dm = DownloadManager.new "http://gps.tanaka.ecc.u-tokyo.ac.jp/shogi/hoge.kif"
    assert dm.is_kifu?
    assert !dm.is_csa?
  end

  def test_is_csa_false
    dm = DownloadManager.new "http://gps.tanaka.ecc.u-tokyo.ac.jp/shogi/hoge.not_allowed"
    assert !dm.is_kifu?
    assert !dm.is_csa?
  end

  def test_download_contents
    dm = DownloadManager.new "http://live3.shogi.or.jp/ryuou/kifu/data/ryuou20090721.kif"
    assert dm.kifu_download
  end
end
