OF_ROOT = ../../..
PROJECT_CFLAGS += -std=c++17
ifeq ($(shell uname -s),Darwin)
PROJECT_AFTER = /usr/libexec/PlistBuddy -c "Delete :NSHighResolutionCapable" -c "Add :NSHighResolutionCapable bool true" bin/$(BIN_NAME).app/Contents/Info.plist
endif
