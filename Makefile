VERSION ?= 0.1.0
CC ?= gcc
PKG_CONFIG ?= pkg-config
BUILD_DIR = build
TEST_BUILD_DIR = $(BUILD_DIR)/test
TARGET = $(BUILD_DIR)/blurred_calculator
TEST_TARGET = $(BUILD_DIR)/test_calculator
SRCS = src/main.c src/blurred_theme.c src/calc_squircle.c src/calc_eval.c src/calc_ui.c
TEST_SRCS = $(SRCS) tests/test_main.c
OBJS = $(patsubst %.c,$(BUILD_DIR)/%.o,$(SRCS))
TEST_OBJS = $(patsubst %.c,$(TEST_BUILD_DIR)/%.o,$(TEST_SRCS))
PKGS = gtk4
PREFIX ?= /usr/local
BINDIR ?= $(PREFIX)/bin
DATADIR ?= $(PREFIX)/share/blurred_calculator
CFLAGS += -std=c17 -Wall -Wextra -Wpedantic -O2 -DDATADIR=\"$(DATADIR)\" $(shell $(PKG_CONFIG) --cflags $(PKGS))
LDFLAGS += $(shell $(PKG_CONFIG) --libs $(PKGS)) -lm
.PHONY: all clean sanitize test install
all: $(TARGET)
$(TARGET): $(OBJS)
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -o $@ $(OBJS) $(LDFLAGS)
$(BUILD_DIR)/%.o: %.c src/calc.h
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@
$(TEST_TARGET): $(TEST_OBJS)
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -DUNIT_TEST -o $@ $(TEST_OBJS) $(LDFLAGS)
$(TEST_BUILD_DIR)/%.o: %.c src/calc.h
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -DUNIT_TEST -c $< -o $@
sanitize: CFLAGS += -O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer
sanitize: LDFLAGS += -fsanitize=address,undefined
sanitize: clean $(TARGET) $(TEST_TARGET)
test: $(TEST_TARGET)
	@if command -v xvfb-run >/dev/null 2>&1; then 		ASAN_OPTIONS=detect_leaks=1 LSAN_OPTIONS=suppressions=tests/lsan.supp xvfb-run -a ./$(TEST_TARGET); 	else 		ASAN_OPTIONS=detect_leaks=1 LSAN_OPTIONS=suppressions=tests/lsan.supp ./$(TEST_TARGET); 	fi
install: $(TARGET)
	install -Dm755 $(TARGET) $(DESTDIR)$(BINDIR)/blurred_calculator
	install -Dm644 src/calc.css $(DESTDIR)$(DATADIR)/calc.css
	install -Dm644 blurred_calculator.desktop $(DESTDIR)$(PREFIX)/share/applications/blurred_calculator.desktop
	install -Dm644 blurred_calculator.svg $(DESTDIR)$(PREFIX)/share/icons/hicolor/scalable/apps/blurred_calculator.svg
clean:
	rm -rf $(BUILD_DIR)
