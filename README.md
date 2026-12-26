# oyainput-plus

[日本語](#日本語) | [English](#english)

詳しい説明（設定項目の一覧など）は [READMEJP.md](READMEJP.md) を見てください。

---

## 日本語

### oyainput-plus とは
Linux で日本語の親指シフト入力（NICOLA）を使えるようにするソフトウェアです。
[inwskatsube/oyainput](https://github.com/inwskatsube/oyainput) を Fcitx5 に対応させた [yq0810/oyainput](https://github.com/yq0810/oyainput) を、さらに改良したフォークです。
プログラム名は `oyainput-plus` なので、本家の `oyainput` と同時にインストールしても衝突しません。
本家を置き換えることを意図したものではありません。

### 本フォークの特徴
- fcitx5, fcitx, ibus の IM に対応し、IME のオン・オフに連動して親指シフトもオン・オフします。
- IME がオフのときでも、バックスペースキーとコロンキーを入れ替えます。
- `KUTOUTENKAKUTEI=TRUE` のとき、句点・読点の後に Ctrl+M を出力して確定します。
- ROYAKEY+6 で［、ROYAKEY+7 で］を出力します。
- ターミナルを開かずに、ログイン時に自動で起動します。
- 状態の確認・一時停止・停止を、コマンドまたはアプリメニューから行えます。結果はデスクトップ通知で知らせます。
- Ctrl+Alt+Shift+Esc で緊急停止できます。
- 押したキーの内容はログに残しません。
- Debian 系だけでなく、Red Hat 系などの他のディストリビューションでも動くように作っています。

MX Linux 25 で動作を確認しています。

### インストール
ビルドに必要なパッケージを入れます（`libnotify` はデスクトップ通知用で、なくても動きます）。

    $ sudo apt install make gcc libnotify-bin              # Debian / Ubuntu / MX Linux
    $ sudo dnf install make gcc kernel-headers libnotify   # Fedora / RHEL 系
    $ sudo pacman -S base-devel libnotify                  # Arch Linux
    $ sudo zypper install make gcc libnotify-tools         # openSUSE

ビルドしてインストールします。

    $ make clean; make; sudo make install

`sudo make install` は次のことを行います。
- `/usr/local/bin/oyainput-plus` をインストールします。
- `sudo` を実行したユーザーの設定ファイル `~/.oyainputconf` がなければ作ります。キーボードが複数あるときは、使うキーボードをその場で選べます。
- アプリメニューに oyainput-plus と、操作用のランチャー（状態を表示・一時停止/再開・停止）を登録します。
- 自動起動の設定を `/etc/xdg/autostart` に入れます。自動起動は `~/.oyainputconf` があるユーザーだけで動きます。

次回のログインから自動で起動します。すぐに起動するには `oyainput-plus --daemon` を実行します。

アンインストールは `sudo make uninstall` です（設定ファイルは削除しません）。

本家の oyainput から乗り換える場合は、本家を停止してから（`pkill -x oyainput`）インストールしてください。設定ファイル `~/.oyainputconf` はそのまま使えます。

### 使い方

    $ oyainput-plus                     # フォアグラウンドで起動 (Ctrl+C で終了)
    $ oyainput-plus --daemon            # バックグラウンドで起動
    $ oyainput-plus --status            # 動作中か、一時停止中かを表示
    $ oyainput-plus --stop              # 終了
    $ oyainput-plus --pause             # 一時停止
    $ oyainput-plus --resume            # 再開
    $ oyainput-plus --toggle            # 一時停止と再開を切り替え
    $ oyainput-plus --list-keyboards    # キーボードの一覧 (KEYBOARDNAME の設定用)
    $ oyainput-plus --init-config       # 設定ファイルがなければ作成
    $ oyainput-plus -v                  # デバッグ情報を表示して起動 (端末から起動したときのみ)
    $ oyainput-plus --help

アプリメニューの「oyainput-plus: 状態を表示」「oyainput-plus: 一時停止/再開」「oyainput-plus: 停止」からも操作できます。Pause キーでも一時停止と再開を切り替えられます。

### 緊急停止
**Ctrl + Alt + Shift + Esc** を押すと、oyainput-plus はキーボードを解放してすぐに終了します。キーボードの入力がおかしくなったときに使ってください。

### ログ
端末なしで動いているときのログは syslog に出力します。

    $ journalctl -t oyainput-plus       # systemd の環境
    $ grep oyainput-plus /var/log/syslog   # rsyslog の環境 (/var/log/messages の場合もあります)

### 設定
設定ファイルは `~/.oyainputconf` です。項目の説明は [READMEJP.md](READMEJP.md) を見てください。

---

## English

### What is this?
Software to emulate the Japanese thumb shift keyboard (oyayubi shift, NICOLA) on Linux.
This is a fork of [yq0810/oyainput](https://github.com/yq0810/oyainput), which is a Fcitx5-compatible fork of the original [inwskatsube/oyainput](https://github.com/inwskatsube/oyainput).
The program is named `oyainput-plus`, so it does not conflict with the original `oyainput`.
It is not intended to replace the original.

### Features of this fork
- Supports fcitx5, fcitx and ibus. Thumb shift turns on and off together with the IME.
- Swaps the Backspace key and the colon key, even when the IME is off.
- With `KUTOUTENKAKUTEI=TRUE`, outputs Ctrl+M after 、 and 。 to commit the text.
- ROYAKEY+6 outputs ［ and ROYAKEY+7 outputs ］.
- Starts automatically at login without opening a terminal.
- Check status, pause and stop from the command line or the application menu, with desktop notifications.
- Emergency stop with Ctrl+Alt+Shift+Esc.
- Never writes the keys you type to the log.
- Designed to work on Red Hat based and other distributions, not only Debian based ones.

Tested on MX Linux 25.

### How to install
Install the build tools (`libnotify` is for desktop notifications and is optional).

    $ sudo apt install make gcc libnotify-bin              # Debian / Ubuntu / MX Linux
    $ sudo dnf install make gcc kernel-headers libnotify   # Fedora / RHEL
    $ sudo pacman -S base-devel libnotify                  # Arch Linux
    $ sudo zypper install make gcc libnotify-tools         # openSUSE

Build and install.

    $ make clean; make; sudo make install

`sudo make install` does the following:
- Installs `/usr/local/bin/oyainput-plus`.
- Creates `~/.oyainputconf` for the user who ran `sudo`, if it does not exist. If several keyboards are found, you can choose one there.
- Adds oyainput-plus and launchers (Status, Pause/Resume, Stop) to the application menu.
- Adds an autostart entry to `/etc/xdg/autostart`. It starts only for users who have `~/.oyainputconf`.

oyainput-plus starts automatically at your next login. To start it now, run `oyainput-plus --daemon`.

To uninstall, run `sudo make uninstall` (config files are kept).

If you are switching from the original oyainput, stop it first (`pkill -x oyainput`). Your `~/.oyainputconf` can be used as is.

### Usage

    $ oyainput-plus                     # run in the foreground (Ctrl+C to exit)
    $ oyainput-plus --daemon            # run in the background
    $ oyainput-plus --status            # show whether it is running and paused/active
    $ oyainput-plus --stop              # stop
    $ oyainput-plus --pause             # pause
    $ oyainput-plus --resume            # resume
    $ oyainput-plus --toggle            # toggle pause/resume
    $ oyainput-plus --list-keyboards    # list keyboards (for KEYBOARDNAME)
    $ oyainput-plus --init-config       # create the config file if it does not exist
    $ oyainput-plus -v                  # print debug messages (terminal only)
    $ oyainput-plus --help

You can also use "oyainput-plus: Status", "oyainput-plus: Pause/Resume" and "oyainput-plus: Stop" in the application menu. The Pause key also toggles pause/resume.

### Emergency stop
Press **Ctrl + Alt + Shift + Esc** to release the keyboard and stop oyainput-plus immediately.

### Logs
When running without a terminal, messages go to syslog.

    $ journalctl -t oyainput-plus
    $ grep oyainput-plus /var/log/syslog

### Configure
The config file is `~/.oyainputconf`. See [READMEJP.md](READMEJP.md) (Japanese) for the settings.
