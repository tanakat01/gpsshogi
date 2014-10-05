;;; Copyright (C) 2011-2014 Team GPS.
;;; 
;;; This program is free software; you can redistribute it and/or modify
;;; it under the terms of the GNU General Public License as published by
;;; the Free Software Foundation; either version 2 of the License, or
;;; (at your option) any later version.
;;; 
;;; This program is distributed in the hope that it will be useful,
;;; but WITHOUT ANY WARRANTY; without even the implied warranty of
;;; MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
;;; GNU General Public License for more details.
;;; 
;;; You should have received a copy of the GNU General Public License
;;; along with this program; if not, write to the Free Software
;;; Foundation, Inc., 51 Franklin St, Fifth Floor, Boston, MA  02110-1301  USA

(ns twitter_clj.title
  (:require [clojure.java.io :as io]
            [clojure.tools.logging :as log]))

(def match-name   (atom ""))
(def black-player (atom ""))
(def white-player (atom ""))

(defn parse
  "Parses a title file. Returns the content of the file; or an empty string if the file not found."
  []
  (let [f (io/file "title")]
    (if (.exists f)
      (let [str (slurp f :encoding "EUC-JP")
            m   (re-find #"(.*)[\(（]先手[:：]\s*(.*),.*後手[:：]\s*(.*)[\)）]" str)]
        (reset! match-name   (nth m 1))
        (reset! black-player (nth m 2))
        (reset! white-player (nth m 3))
        str)
      "")))

