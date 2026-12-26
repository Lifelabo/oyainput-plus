# oyainput-plus

## 本フォークについて（日本語訳）
これは [yq0810/oyainput](https://github.com/yq0810/oyainput) のフォークです。yq0810/oyainput は、オリジナルの [inwskatsube/oyainput](https://github.com/inwskatsube/oyainput) を Fcitx5 に対応させたフォークです。
本フォークのプログラム名は `oyainput-plus` です（本家の `oyainput` と同時にインストールしても衝突しません）。
本フォークには次の特徴があります。
- (1) fcitx5, fcitx, ibusのIMに対応しています。
- (2) IME がオフのときでも、バックスペースキーとコロンキーを入れ替えます。
- (3) .oyainputconf に KUTOUTENKAKUTEIの項目を追加しました。KUTOUTENKAKUTEI=TRUE のとき、oyainput は句点・読点の後に Ctrl+M を出力します。
- (4) ROYAKEY+6で［、ROYAKEY+7で］が出力されます。
- (5) 端末なしで動かせます。`--status`, `--stop`, `--pause`, `--resume`, `--toggle` で、動作中の oyainput-plus を確認・操作できます。
- (6) 押したキーの内容はログに出力しません（`-v` を付けて端末から起動したときだけ、デバッグ用に表示します）。端末なしで動いているときのログは syslog（`journalctl -t oyainput-plus` または `/var/log/syslog` など）に出力します。

本フォークはオリジナル版を置き換えることを意図したものではありません。
MX Linux 25 で動作を確認しています。

## oyainput（日本語訳）
日本語親指シフトキーボードをエミュレートするソフトウェア

### これは何？
日本語親指シフトキーボード（親指シフトキーボード）をエミュレートするソフトウェアです。
Linux専用です。Ubuntu 16.04LTS 以降を推奨します。

### インストール方法
ターミナルで次のコマンドを入力するだけで、ビルドとインストールができます。

$ make clean; make; sudo make install

うまくいかない場合は、コンパイルのために GNU make と gcc をインストールする必要があります。

$ sudo apt-get install -y make gcc

注意：sudo を実行できるか、su コマンドで root になれる必要があります。

`sudo make install` は次のことを行います。
- `/usr/local/bin/oyainput-plus` をインストールします。
- インストールしたユーザー（`sudo` を実行したユーザー）の設定ファイル `~/.oyainputconf` がなければ作ります。キーボードが複数あるときは、使うキーボードをその場で選べます。
- アプリメニューに oyainput-plus を登録します。
- 自動起動の設定を `/etc/xdg/autostart` に入れます。自動起動は `~/.oyainputconf` があるユーザーだけで動きます。他のユーザーも使う場合は、そのユーザーで `oyainput-plus --init-config` を実行してください。自動起動を止めたいユーザーは、デスクトップの「自動起動」の設定でオフにできます。

`sudo make uninstall` でアンインストールできます（設定ファイルは削除しません）。

### 使い方

    $ oyainput-plus [ユーザー名]        # フォアグラウンドで起動 (Ctrl+C で終了)
    $ oyainput-plus --daemon            # バックグラウンドで起動
    $ oyainput-plus --status            # 動作中か、一時停止中かを表示
    $ oyainput-plus --stop              # 終了
    $ oyainput-plus --pause / --resume / --toggle   # 一時停止 / 再開 / 切り替え
    $ oyainput-plus --list-keyboards    # キーボードの一覧 (KEYBOARDNAME の設定用)
    $ oyainput-plus --init-config       # 設定ファイルがなければ作成
    $ oyainput-plus --help

一般ユーザーが指定できるユーザー名は自分自身だけです（他のユーザーを指定できるのは root だけです）。

### 設定
設定ファイルは初回実行時に作成されます。
場所は `(ホームディレクトリ)/.oyainputconf` です。

# oyainput
software to emulate Japanese thum shift keyboard (oyayubi-shift keyboard)


# What is this?
It is software to emulate Japanese thum shift keyboard(oyayubi shift keyboard).
This is only for Linux, recommend Ubuntu 16.04LTS or Higher.


# How to install
Simply enter commands as follows on terminal to make and install.

$ make clean; make; sudo make install

If not, You need install gnu make and gcc, to compile.

$ sudo apt-get install -y make gcc

Note. You must be able to run sudo, or need to be root with su command.


# Usage

$ oyainput [username]


# Configure
Conig file is made on first run. 
location is`(Home Dir)/.oyainputconf`


