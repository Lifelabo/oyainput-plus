CC := gcc
CFLAGS := -g -Wall -Wextra -std=gnu99
LDFLAGS :=
LIBS :=
INCLUDE :=
SRC_DIR := ./src
OBJ_DIR := ./obj
SOURCES := $(wildcard $(SRC_DIR)/*.c)
OBJS := $(subst $(SRC_DIR),$(OBJ_DIR), $(SOURCES:.c=.o))
TARGET := oyainput-plus
SUPERUSER := root
VERSION := 1.2

# インストール先。パッケージを作るときは DESTDIR を指定する
# (DESTDIR を指定したときは、ユーザーの設定ファイルは作らない)
PREFIX ?= /usr/local
DESTDIR ?=
INST_LIB_DIR := $(PREFIX)/lib/$(TARGET)
INST_BIN_DIR := $(PREFIX)/bin
APPS_DIR := $(PREFIX)/share/applications
ICON_DIR := $(PREFIX)/share/icons/hicolor/scalable/apps
# XDG の自動起動ディレクトリ。/usr/local/etc は読まれないため /etc に置く
AUTOSTART_DIR := /etc/xdg/autostart

APP_ID := com.github.lifelabo.oyainput-plus
DESKTOP_FILE := packaging/$(APP_ID).desktop
# 状態表示・一時停止/再開・停止のランチャー
LAUNCHERS := status toggle stop
AUTOSTART_FILE := packaging/autostart/$(APP_ID).desktop
ICON_FILE := packaging/$(APP_ID).svg


$(TARGET): $(OBJS) $(LIBS)
	$(CC) -o $@ $(OBJS) $(LDFLAGS)

$(OBJ_DIR)/%.o: $(SRC_DIR)/%.c
	@if [ ! -d $(OBJ_DIR) ]; \
		then echo "mkdir -p $(OBJ_DIR)" ; \
		mkdir -p $(OBJ_DIR); fi
	$(CC) $(CFLAGS) $(INCLUDE) -o $@ -c $<


all: $(TARGET)
	chown $(SUPERUSER) $(TARGET)
	chmod u+s $(TARGET)

check-root:
	@if [ -z "$(DESTDIR)" ] && [ "$$(id -u)" != "0" ]; then \
		echo "error: run as root: sudo make $(MAKECMDGOALS)"; exit 1; fi

install: check-root $(TARGET)
	install -d $(DESTDIR)$(INST_LIB_DIR) $(DESTDIR)$(INST_BIN_DIR)
	install -m 4755 $(TARGET) $(DESTDIR)$(INST_LIB_DIR)/$(TARGET)
	@if [ -z "$(DESTDIR)" ]; then chown $(SUPERUSER) $(INST_LIB_DIR)/$(TARGET); \
		chmod 4755 $(INST_LIB_DIR)/$(TARGET); fi
	ln -s -f $(INST_LIB_DIR)/$(TARGET) $(DESTDIR)$(INST_BIN_DIR)/$(TARGET)
	install -D -m 644 $(DESKTOP_FILE) $(DESTDIR)$(APPS_DIR)/$(APP_ID).desktop
	for l in $(LAUNCHERS); do \
		install -D -m 644 packaging/$(APP_ID)-$$l.desktop $(DESTDIR)$(APPS_DIR)/$(APP_ID)-$$l.desktop || exit 1; \
	done
	install -D -m 644 $(ICON_FILE) $(DESTDIR)$(ICON_DIR)/$(APP_ID).svg
	install -D -m 644 $(AUTOSTART_FILE) $(DESTDIR)$(AUTOSTART_DIR)/$(APP_ID).desktop
	@if [ -z "$(DESTDIR)" ]; then $(MAKE) --no-print-directory post-install; fi
	@echo "install success."

# DESTDIR なしでインストールしたときだけ実行する
post-install:
	-@command -v update-desktop-database >/dev/null 2>&1 && \
		update-desktop-database -q $(APPS_DIR) || true
	-@command -v gtk-update-icon-cache >/dev/null 2>&1 && \
		gtk-update-icon-cache -q -t $(PREFIX)/share/icons/hicolor || true
	@if [ -n "$$SUDO_USER" ] && [ "$$SUDO_USER" != "root" ]; then \
		$(INST_BIN_DIR)/$(TARGET) --init-config "$$SUDO_USER"; \
	else \
		echo "note: To use $(TARGET), run as your user (not root): $(TARGET) --init-config"; \
	fi
	@echo "$(TARGET) will start automatically at the next login."
	@echo "To start it now: $(TARGET) --daemon"

clean:
	$(RM) $(OBJS) $(TARGET)
	@if [ -e $(OBJ_DIR) ]; then \
		echo "rmdir $(OBJ_DIR)"; \
		rmdir $(OBJ_DIR); fi
	@echo "clean success."

# ユーザーの設定ファイル (~/.oyainputconf) は削除しない
uninstall: check-root
	rm -f $(DESTDIR)$(INST_BIN_DIR)/$(TARGET)
	rm -rf $(DESTDIR)$(INST_LIB_DIR)
	rm -f $(DESTDIR)$(APPS_DIR)/$(APP_ID).desktop
	for l in $(LAUNCHERS); do rm -f $(DESTDIR)$(APPS_DIR)/$(APP_ID)-$$l.desktop; done
	rm -f $(DESTDIR)$(ICON_DIR)/$(APP_ID).svg
	rm -f $(DESTDIR)$(AUTOSTART_DIR)/$(APP_ID).desktop
	@echo "uninstall success."

.PHONY: all install post-install check-root clean uninstall
