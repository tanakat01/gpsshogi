(ns twitter_clj.test.snapshot
  (:use [twitter_clj.snapshot])
  (:use [clojure.test])
  (:require [twitter_clj.common :as common]
            [twitter_clj.engine_controler :as ec]))


(deftest test-take-pv []
  (reset! common/pv [(ec/parse-line "info depth 5 seldepth 0 time 34 score cp -1148897 nodes 3802 nps 111823 pv resign")])
  (is (= "-1148897 " (take-pv 104))))
  
  
