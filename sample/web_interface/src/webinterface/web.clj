(ns webinterface.web
  (:import [java.io File])
  (:require [webinterface.kifToCsa :as kifToCsa] 
            [webinterface.gps :as gps]
            [webinterface.shogiserver :as shogiserver]
            [clojure.java.io :as io]
            [clojure.string :as str]
            [clojure.tools.logging :as log]
            [compojure.core :refer [defroutes GET PUT POST DELETE ANY]]
            [compojure.handler :as handler]
            [compojure.route :as route]
            [environ.core :as env]
            [hiccup.core :refer [html h]]
            [hiccup.form :as f]
            [ring.middleware.stacktrace :as trace]
            [ring.middleware.session :as session]
            [ring.middleware.logger :as middlelogger]
            [ring.middleware.multipart-params :as mp]
            [ring.adapter.jetty :as jetty]))

(def ^:dynamic *version* "1.0.2")

(def ^:dynamic *title* "GPS将棋 Web設定ページ")


(defn upload-file
  [file]
  "Saving an uploaded file into a temporary file, return the temporary file
  as java.io.File."
  (let [tempfile (File/createTempFile "webInterface" ".tmp")]
    (io/copy file (io/as-file tempfile))
    tempfile))

(defn finish-html
  [params]
  (let [turn       (:turn params)
        radiomove  (:radiomove params)
        selectmove (:selectmove params)
        thinktime  (* 60 (Integer. (:thinktime params))) ; seconds
        byoyomi    (Integer. (:byoyomi params))]
    (if radiomove
      (let [game-name (gps/generate-regular-game-name thinktime byoyomi)]
        (gps/spawn-gps game-name turn))
      (let [cut-moves (take (inc (Integer/valueOf selectmove))
                            (str/split (:csamoves params) #"\s"))
            game-name (gps/generate-buoy-game-name thinktime byoyomi)]
        (shogiserver/set-specified-position turn cut-moves game-name)
        (gps/spawn-gps game-name turn)))
    (html
      [:html
        [:head
          [:meta {:http-equiv "Content-Type" :content "text/html; charset=utf-8"}]
          [:title *title*]]
        [:body
          [:p "登録しました。"]
          [:a {:href "./"} "戻る"]
        ]])))

(defn index-html
  [params]
  (let [moves (if (:kifu params)
                (kifToCsa/convert-kifu (get-in params [:kifu :tempfile]))
                [])
        turn       (or (:turn params) "black")
        radiomove  (Integer/valueOf (or (:radiomove params) -1))
        ;selectmove (Integer/valueOf (or (:selectmove params) -1))
        selectmove -1]
    (html
      [:html
        [:head
          [:meta {:http-equiv "Content-Type" :content "text/html; charset=utf-8"}]
          [:style
           "div.footer {text-align: right; font-size: 80%;}"]
          [:title *title*]]
            [:body
              [:h1 [:a {:href "./"} *title*]]
              (if (gps/gps-running?)
                (list
                  [:p {:style "color:red"}
                         "稼働中のGPS将棋があります。「送信」すると稼働中のものは強制終了されます。"]
                  [:hr]))
              [:form {:action "post" :method "post" :enctype "multipart/form-data"}
                [:p [:b "1. 局面の指定"] [:br]
                  "初形" (f/radio-button "radiomove" (<= 0 radiomove) 1) [:br]
                  "ないしは"
                  (if (empty? moves)
                    [:div "棋譜ファイルから指定: " (f/file-upload "kifu")
                      [:input {:type "submit" :name "submitkifu" :value "棋譜の送信"}]]
                    [:div "局面を選択: "
                        [:select {:name "selectmove"}
                          (f/select-options (map-indexed (fn [idx itm]
                                                          [(format "% 3d: %s" (inc idx) itm) idx])
                                                        moves)
                                            selectmove)]])
                  (if (not (empty? moves))
                    (f/hidden-field "csamoves" (str/join " " moves)))]
                [:p [:b "2. 先後の指定"] [:br]
                  "人間が"
                  [:select {:name "turn"}
                    (f/select-options [["先手" "black"] ["後手" "white"]] turn)]]
                [:p [:b "3. 対局条件の指定"] [:br]
                   "持ち時間: " (f/text-field "thinktime" 30) "分" [:br] 
                   "秒読み: "   (f/text-field "byoyomi"   30) "秒"]
                [:p [:input {:type "submit" :name "submitall" :value "登録"}]]]
              [:hr]
              [:div {:class "footer"} "version " *version*]
            ]])))

(defroutes main-routes
  (GET ["/"] {}
    {:status  200
     :headers {"Content-Type"  "text/html; charset=utf-8"}
     :body    (index-html {})})
  (mp/wrap-multipart-params 
    (POST ["/post"] {params :params}
      (cond
        (not (empty? (:submitkifu params))) ; Upload a kifu file
          {:status  200
          :headers {"Content-Type"  "text/html; charset=utf-8"}
          :body    (index-html params)}
        (not (empty? (:submitall params)))  ; Regist butten was pushed
          (if (and (not (nil? (:turn params)))
                   (or (not (nil? (:radiomove params)))
                       (not (nil? (:selectmove params)))))
            {:status  200
            :headers {"Content-Type"  "text/html; charset=utf-8"}
            :body    (finish-html params)}
            {:status  200
            :headers {"Content-Type"  "text/html; charset=utf-8"}
            :body    (index-html params)})
        :else                               ; Safety. This will never happen.
            {:status  200
            :headers {"Content-Type"  "text/html; charset=utf-8"}
            :body    (index-html params)})))
  (ANY "*" []
    (route/not-found (slurp (io/resource "404.html")))))

(defn wrap-error-page [handler]
  (fn [req]
    (try (handler req)
         (catch Exception e
           {:status 500
            :headers {"Content-Type" "text/html"}
            :body (slurp (io/resource "500.html"))}))))

; do not work
(defn wrap-charset
  [handler] 
  (fn [request] 
    (if-let [response (handler request)] 
      (if-let [content-type (get-in response [:headers "Content-Type"])] 
        (if (.contains content-type "charset") 
          response 
          (assoc-in response 
                    [:headers "Content-Type"] 
                    (str content-type "; charset=utf-8"))) 
        response)))) 

(def app
  (-> (handler/site main-routes)
      middlelogger/wrap-with-logger
      ((if (env/env :production)
        wrap-error-page
        trace/wrap-stacktrace))))

;(defn -main [& [port]]
;  (let [port (Integer. (or port (env :port) 3000))]
;    (jetty/run-jetty (-> #'app
;                         ((if (env :production)
;                            wrap-error-page
;                            trace/wrap-stacktrace)))
;                     {:port port :join? false})))

;; For interactive development:
;; (.stop server)
;; (def server (-main))
