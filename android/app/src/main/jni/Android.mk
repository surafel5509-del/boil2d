# ============================================================
#  boil2d — Android NDK build
#
#  Builds the engine + demo game into libboil2d-game.so and
#  links the SFML Android modules. Expects the SFML Android
#  SDK installed at $NDK/sources/third_party/sfml (see
#  docs/ANDROID.md) and third-party sources in <repo>/deps.
# ============================================================
LOCAL_PATH := $(call my-dir)

REPO_ROOT  := $(LOCAL_PATH)/../../../../..
ENGINE_DIR := $(REPO_ROOT)/engine
GAME_DIR   := $(REPO_ROOT)/game
JSONCPP_DIR := $(REPO_ROOT)/lib/jsoncpp
BOX2D_DIR  := $(REPO_ROOT)/deps/box2d

include $(CLEAR_VARS)

LOCAL_MODULE := boil2d-game

LOCAL_C_INCLUDES := \
    $(ENGINE_DIR)/include \
    $(GAME_DIR)/include \
    $(JSONCPP_DIR) \
    $(BOX2D_DIR)/include \
    $(BOX2D_DIR)/src

# engine + game + jsoncpp + box2d sources (paths relative to LOCAL_PATH)
ENGINE_SRC := $(wildcard $(ENGINE_DIR)/src/*.cpp) \
              $(wildcard $(ENGINE_DIR)/src/*/*.cpp)
GAME_SRC   := $(wildcard $(GAME_DIR)/src/*.cpp)
JSON_SRC   := $(wildcard $(JSONCPP_DIR)/*.cpp)
BOX2D_SRC  := $(wildcard $(BOX2D_DIR)/src/*.cpp) \
              $(wildcard $(BOX2D_DIR)/src/*/*.cpp)

LOCAL_SRC_FILES := $(subst $(LOCAL_PATH)/,,$(ENGINE_SRC)) \
                   $(subst $(LOCAL_PATH)/,,$(GAME_SRC)) \
                   $(subst $(LOCAL_PATH)/,,$(JSON_SRC)) \
                   $(subst $(LOCAL_PATH)/,,$(BOX2D_SRC))

LOCAL_CPPFLAGS += -std=c++17 -O2
LOCAL_LDLIBS   := -llog

# SFML shared modules + the SFML activity bootstrap.
# Use the "-d" suffixed module names when linking a debug SFML build.
LOCAL_SHARED_LIBRARIES := sfml-system sfml-window sfml-graphics sfml-audio sfml-activity
LOCAL_WHOLE_STATIC_LIBRARIES := sfml-main

include $(BUILD_SHARED_LIBRARY)

$(call import-module,third_party/sfml)
