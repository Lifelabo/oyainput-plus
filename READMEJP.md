# oyainput-plus

Linux で日本語の親指シフト入力（NICOLA）を使えるようにするソフトウェアです。

このリポジトリは、[inwskatsube/oyainput](https://github.com/inwskatsube/oyainput) を Fcitx5 に対応させた [yq0810/oyainput](https://github.com/yq0810/oyainput) のフォークです。
プログラム名は `oyainput-plus` なので、本家の `oyainput` と同時にインストールしても衝突しません。
本家を置き換えることを目的としたものではありません。ご利用の際は自己責任でお願いいたします。
MX Linux 25 で動作を確認しています。

# このソフトについて

MozcやAnthy、libkccなど、主要な日本語入力システムに対応します。
インプットメソッドフレームワークは fcitx5、fcitx、ibus に対応し、日本語入力のオン・オフに連動して親指シフトもオン・オフします。
Debian 系だけでなく、Red Hat 系などの他のディストリビューションでも動くように作っています。

本家の oyainput からの主な変更点は次のとおりです。

* IME がオフのときでも、バックスペースキーとコロンキーを入れ替えます。
* `KUTOUTENKAKUTEI=TRUE` のとき、句点・読点の後に Ctrl+M を出力して確定します。
* ROYAKEY+6 で［、ROYAKEY+7 で］を出力します。
* ターミナルを開かずに、ログイン時に自動で起動します。
* 状態の確認・一時停止・停止を、コマンドまたはアプリメニューから行えます。結果はデスクトップ通知で知らせます。
* Ctrl+Alt+Shift+Esc で緊急停止できます。
* 押したキーの内容はログに残しません。

# インストール方法

まず、ビルドに必要なパッケージを入れます。`libnotify` はデスクトップ通知に使います（なくても動きます）。

    $ sudo apt install make gcc libnotify-bin              # Debian / Ubuntu / MX Linux
    $ sudo dnf install make gcc kernel-headers libnotify   # Fedora / RHEL 系
    $ sudo pacman -S base-devel libnotify                  # Arch Linux
    $ sudo zypper install make gcc libnotify-tools         # openSUSE

次に、ターミナルから以下のコマンドを入力します。インストールには管理者(root)権限が必要です。

    $ make clean; make; sudo make install

`sudo make install` は次のことを行います。

* `/usr/local/bin/oyainput-plus` をインストールします。
* `sudo` を実行したユーザーの設定ファイル `~/.oyainputconf` がなければ作ります。キーボードが複数あるときは、使うキーボードをその場で選べます。
* アプリメニューに oyainput-plus と、操作用のランチャー（状態を表示・一時停止/再開・停止）を登録します。
* 自動起動の設定を `/etc/xdg/autostart` に入れます。

次回のログインから自動で起動します。すぐに起動するには次のコマンドを実行します。

    $ oyainput-plus --daemon

自動起動は、設定ファイル `~/.oyainputconf` があるユーザーだけで動きます。
同じパソコンの他のユーザーも使う場合は、そのユーザーで `oyainput-plus --init-config` を実行してください。
自動起動を止めたいときは、デスクトップの「自動起動」（セッションと起動）の設定でオフにします。

アンインストールするには次のコマンドを実行します（設定ファイルは削除しません）。

    $ sudo make uninstall

本家の oyainput から乗り換える場合は、本家を停止してからインストールしてください（`pkill -x oyainput`）。
設定ファイル `~/.oyainputconf` はそのまま使えます。
本家を自動起動している場合は、その設定も削除してください。

# 使い方

    $ oyainput-plus [username]

フォアグラウンドで起動します。Ctrl+C で終了します。
usernameは利用するユーザー名を指定します。省略した場合は、現在のユーザーになります。
一般ユーザーが指定できるのは自分自身だけです（他のユーザーを指定できるのは root だけです）。

## オプション

    -d, --daemon          バックグラウンドで起動します
    -v, --verbose         デバッグ情報を表示します（端末から起動したときのみ）
    --status              動作中か、一時停止中かを表示します
    --stop                終了します
    --pause               一時停止します
    --resume              再開します
    --toggle              一時停止と再開を切り替えます
    --list-keyboards      キーボードの一覧を表示します（KEYBOARDNAME の設定用）
    --init-config [user]  設定ファイルがなければ作ります
    -h, --help            ヘルプを表示します

## アプリメニューからの操作

アプリメニューに次の項目が登録されます。メニューの検索欄に `oyainput` と入力すると見つかります。

* oyainput-plus：起動します
* oyainput-plus: 状態を表示：動作中か、一時停止中かを通知で表示します
* oyainput-plus: 一時停止/再開：一時停止と再開を切り替えます
* oyainput-plus: 停止：終了します

Pause キーでも一時停止と再開を切り替えられます。

## デスクトップ通知

端末なしで動いているときは、起動・終了・一時停止・再開・エラーをデスクトップ通知で知らせます。
通知には `notify-send` コマンドを使います（インストール方法を参照）。
通知が不要な場合は、設定ファイルに `NOTIFY=FALSE` と書きます（エラーは常に通知します）。

## 緊急停止

**Ctrl + Alt + Shift + Esc** を押すと、oyainput-plus はキーボードを解放してすぐに終了します。
キーボードの入力がおかしくなったときに使ってください。
Esc の代わりに使うキーは、設定ファイルの `EMERGENCYKEY` で変えられます。

## ログ

端末から起動したときは、メッセージを端末に表示します。
端末なしで動いているときは、syslog に出力します。

    $ journalctl -t oyainput-plus          # systemd の環境
    $ grep oyainput-plus /var/log/syslog   # rsyslog の環境 (/var/log/messages の場合もあります)

押したキーの内容はログに出力しません。

# 設定ファイルについて
設定ファイルは、インストール時（または初回起動時）にホームディレクトリ下に以下の名前で作成されます。

    (HOMEDIR)/.oyainputconf

## 項目の説明 

1行ごとに、 `設定項目=設定値 ` という書式で記述します。  
各設定項目の説明を以下に記述します。  
 
    KEYBOARDNAME=キーボード名

キーボードが複数あるときに、使うキーボードを指定します。
キーボード名は `oyainput-plus --list-keyboards` で確認できます。名前の先頭部分だけでも指定できます。
 
    LOYAKEY=キー名 

左親指シフトキーを設定します。
 
    ROYAKEY=キー名 

右親指シフトキーを設定します。
 
    ONKEY=キー名 

oyainput-plusを一時停止状態から再開します。
 
    OFFKEY=キー名 

oyainput-plusを一時停止状態にします。
 
    CHARTIME=数字

文字->親指同時打鍵検出許容期間(ミリ秒)を設定します。(デフォルト200)

    OYATIME=数字

親指->文字同時打鍵検出許容期間(ミリ秒)を設定します(デフォルト200)

    NICOLATIME=数字 

親指キー単独打鍵の判定時間(ミリ秒)を設定します。(デフォルト50)

    KUTOUTENKAKUTEI=TRUE または FALSE

TRUEにすると、@キーによる「、」とqキーによる「。」の後にCtrl+Mを出力して確定します。(デフォルトFALSE)

    NOTIFY=TRUE または FALSE

FALSEにすると、起動・終了・一時停止のデスクトップ通知を出しません。エラーは常に通知します。(デフォルトTRUE)

    EMERGENCYKEY=キー名

緊急停止に使うキーを設定します。Ctrl+Alt+Shift+このキーで oyainput-plus を終了します。NONEを指定すると緊急停止を無効にします。(デフォルトESC)
 
    IM=連携対象のインプットメソッドフレームワーク名 

この設定は特に指定しなくて自動で設定されるはずです。
が、特に手動で設定する場合のみ指定します。    
日本語モードのONとOFFに合わせて、親指シフトモードのONとOFFを自動で切り替えます。  
現在設定可能なのはfcitx5、fcitxおよびibusになります。 (「IM=fcitx5」「IM=fcitx」「IM=ibus」)  
noneを指定するとONとOFFの自動連動を停止します。この場合はPAUSEキーなどを押すことで、手動でoyainput-plusのONとOFFの切り替えを行います。
  
fcitxの場合は設定が下記のようになっていることを確認してください。  
「入力メソッドの設定」で  

* １番最初に直接入力（キーボードまたはキーボードレイアウト名） 
* ２番目に変換エンジン（Mozc、Anthyなど） 

となるように設定します。 
これで入力メソッドのオンとオフに連動して親指シフトもオン状態とオフ状態が自動で切り替わります。  

    KEYADD=(キー名):(出力ローマ字) 

通常打鍵時のキーを追加（または置換）します。
 
    LKEYADD=(キー名):(出力ローマ字) 

左親指キー同時打鍵時のキーを追加（置換）します。

    RKEYADD=(キー名):(出力ローマ字) 

右親指キー同時打鍵時のキーを追加（置換）します
 

### 設定で指定可能なキー
キー名は以下が指定可能です。  

    SPACE,A,B,C,D,E,F,G,H,I,J,K,L,M,N,O,P,Q,R,S,T,U,V,W,X,Y,Z,
    1,2,3,4,5,6,7,8,9,0,F1,F2,F3,F4,F5,F6,F7,F8,F9,F10,F11,F12,F13,
    MINUS,SEMICOLON,APOSTROPHE,GRAVE,BACKSLASH,COMMA,DOT,SLASH,
    ZENKAKUHANKAKU,KATAKANA,HIRAGANA,HENKAN,KATAKANAHIRAGANA,MUHENKAN,
    ESC,EQUAL,BACKSPACE,TAB,LEFTBRACE,RIGHTBRACE,ENTER,
    LEFTCTRL,RIGHTCTRL,LEFTSHIFT,RIGHTSHIFT,LEFTALT,RIGHTALT,
    HOME,SCREENLOCK,CAPSLOCK,NUMLOCK,SCROLLLOCK,
    SCROLLUP,SCROLLDOWN,UP,DOWN,LEFT,RIGHT,PAGEUP,PAGEDOWN,
    KP0,KP1,KP2,KP3,KP4,KP5,KP6,KP7,KP8,KP9,KPMINUS,KPPLUS,KPDOT,
    KPJPCOMMA,KPENTER,KPSLASH,KPLEFTPAREN,KPRIGHTPAREN,KPASTERISK,
    102ND,RO,SYSRQ,END,INSERT,DELETE,YEN,LEFTMETA,RIGHTMETA,
 
出力ローマ字は以下が指定可能です。  

    A,I,U,E,O,KA,KI,KU,KE,KO,SA,SI,SU,SE,SO,TA,TI,TU,TE,TO,
    NA,NI,NU,NE,NO,HA,HI,HU,HE,HO,MA,MI,MU,ME,MO,YA,YI,YU,YE,YO,
    RA,RI,RU,RE,RO,GA,GI,GU,GE,GO,ZA,ZI,ZU,ZE,ZO,DA,DI,DU,DE,DO,
    BA,BI,BU,BE,BO,PA,PI,PU,PE,PO,WA,WI,WU,WE,WO,XA,XI,XU,XE,XO,
    XYA,XYI,XYU,XYE,XYO,XTU,NN,VU,DEL,BS,QUESTION,
    SLASH,TILDE,LKAGI,RKAGI,LBRACKET,RBRACKET,LPAREN,RPAREN,
    0,1,2,3,4,5,6,7,8,9,MINUS,PERIOD,COMMA,KUTEN,KUTOUTEN,
    NAKAGURO,DAKUTEN,HANDAKUTEN


# 謝辞
当ソフトの同時打鍵アルゴリズムは日笠健氏開発の『親指ひゅんＱ』の
付属資料である「同時打鍵ステートマシン」の項にあるアルゴリズムに
基づき実装しました。貴重な資料を公開いただいた日笠氏に深く感謝
いたします。

