OF_ROOT = ../../..
GLES_VERSION ?= 3
PROJECT_CFLAGS += -std=c++17
PROJECT_DEFINES += OFX_GAME_LUT_ES_VERSION=$(GLES_VERSION)
ifeq ($(VALIDATE),1)
PROJECT_DEFINES += OFX_GAME_LUT_VALIDATE
PROJECT_CFLAGS += -fexceptions
PROJECT_LDFLAGS += -fexceptions
endif
ifeq ($(GLES_VERSION),2)
PROJECT_DEFINES += TARGET_FORCE_GLES_2
endif
ifneq ($(filter emscripten,$(PLATFORM_OS))$(findstring emcc,$(CC)),)
PROJECT_LDFLAGS += --shell-file web/shell.html
ifeq ($(GLES_VERSION),2)
# oF core also needs the ES2 guard, not just this app/addon's translation units.
# Export to recursive core makes; keep the value stable across recursive reads.
export CXXFLAGS := $(filter-out -DTARGET_FORCE_GLES_2,$(CXXFLAGS)) -DTARGET_FORCE_GLES_2
# Current oF initialises its renderer as ES3 after a successful first context
# request. Force its fallback branch (which selects ES2); the link cap prevents
# creating WebGL2. See README for the upstream window issue.
PROJECT_DEFINES += OF_WEBGL_VERSION=2
PROJECT_LDFLAGS += -sFULL_ES3=0 -sWEBGL2_BACKWARDS_COMPATIBILITY_EMULATION=0 -sFULL_ES2=1 -sMIN_WEBGL_VERSION=1 -sMAX_WEBGL_VERSION=1
else
PROJECT_DEFINES += OF_WEBGL_VERSION=2 USE_WEBGL2
PROJECT_LDFLAGS += -sMIN_WEBGL_VERSION=2 -sMAX_WEBGL_VERSION=2
endif
endif
