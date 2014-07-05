(defproject twitter_clj "1.0.1"
  :description "twitter bot using gpssui"
  :url "http://gps.tanaka.ecc.u-tokyo.ac.jp/gpsshogi/"
  :license {:name "GPLv2 or later"
            :comments "Copyright (C) 2014 Team GPS."}
  :repositories {"debian" {:url "file:///usr/share/maven-repo"}}
  :jvm-opts ["-server"]
  :dependencies [[org.clojure/clojure "1.6.0"]
                 [org.clojure/clojure-contrib "1.2.0"]
                 [log4j "1.2.17"]
                 [org.twitter4j/twitter4j-core "3.0.6"]]
  :aot [twitter_clj.common
        twitter_clj.engine
        twitter_clj.engine_controler
        twitter_clj.ki2
        twitter_clj.snapshot
        twitter_clj.subprocess
        twitter_clj.twitter
        twitter_clj.usi_converter]
  :main twitter_clj.engine_controler
  :run-aliases {:usi_converter twitter_clj.usi_converter
                :tweet         twitter_clj.twitter})

