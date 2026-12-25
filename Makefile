rwildcard = $(foreach d,$1,$(wildcard $d/$2) $(call rwildcard,$(wildcard $d/*),$2))
inc = c += 1
cnt = $(words $c)
progchars =      
progchar = $(word $(shell echo $$(($(cnt) % $(words $(progchars)) + 1))),$(progchars))

define putprog
	$(eval $(inc))
	@printf '$(progchar) [$(cnt)/$(OBJCOUNT)] $@\e[K\e[G'
endef

PREFIX ?= /usr/local
BUILD ?= release
VECTORIZATION ?= dynamic

CC ?= gcc
CFLAGS += $(shell pkg-config --cflags sdl3) -Iinclude -Wall -Wextra -Wpedantic -std=c23
DEPFLAGS += -MMD -MP
LDFLAGS += $(shell pkg-config --libs sdl3) -Wno-lto-type-mismatch

ifndef DRYRUN
OBJCOUNT := $(shell $(MAKE) -n $(MAKECMDGOALS) DRYRUN=1 | grep -c '\-o')
endif

ifeq ($(BUILD),debug)
OPTFLAGS += -Og -ggdb
CFLAGS += -fsanitize=address
LDFLAGS += -fsanitize=address
else
ifeq ($(BUILD),release)
OPTFLAGS += -O3 -ffast-math -flto=auto
else
$(error Invalid build option '$(BUILD)'. Valid options are 'release' or 'debug')
endif
endif

ifeq ($(VECTORIZATION),dynamic)
BASE_VECTORIZATION_FLAGS = -DSD_DISPATCH_DYNAMIC
OBJS_VECTORIZE = $(foreach v,$(SIMD_VARIANTS),$(OBJS_VECTORIZE_$v))
DEPS_VECTORIZE = $(foreach v,$(SIMD_VARIANTS),$(DEPS_VECTORIZE_$v))
else
ifeq ($(VECTORIZATION),static)
BASE_VECTORIZATION_FLAGS = -DSD_DISPATCH_STATIC
else
$(error Invalid vectorization option '$(VECTORIZATION)'. Valid options are 'static' or 'dynamic')
endif
endif

ifdef EMSCRIPTEN
CFLAGS += -pthread -mrelaxed-simd
LDFLAGS += -pthread -sPROXY_TO_PTHREAD -sPTHREAD_POOL_SIZE=navigator.hardwareConcurrency
LDFLAGS += -sALLOW_MEMORY_GROWTH=1 -sGROWABLE_ARRAYBUFFERS=2 -sMAXIMUM_MEMORY=1gb
LDFLAGS += --embed-file assets/Nalovardo
LDFLAGS += --embed-file assets/teapot_surface1.norm
LDFLAGS += --embed-file assets/txmono-9x16.png
endif

SRCDIR = src
BLDBASE = build
BLDDIR = $(BLDBASE)/$(BUILD)

SRCS = $(call rwildcard,$(SRCDIR),*.c)
OBJS = $(SRCS:%.c=$(BLDDIR)/%.o)
DEPS = $(SRCS:%.c=$(BLDDIR)/%.d)
BIN = $(BLDDIR)/threefold$(if $(EMSCRIPTEN),.html)

SRCS_VECTORIZE += $(SRCDIR)/3D/TX_Rasterization.c
SRCS_VECTORIZE += $(SRCDIR)/3D/TX_Geometry.c
SRCS_VECTORIZE += $(SRCDIR)/3D/TX_Transform.c
SRCS_VECTORIZE += $(SRCDIR)/Bitmap/TX_Window.c
SRCS_VECTORIZE += $(SRCDIR)/Bitmap/TX_Canvas.c
SRCS_VECTORIZE += $(SRCDIR)/Shade/TX_Lighting.c
SRCS_VECTORIZE += $(SRCDIR)/Shade/TX_Fill.c
SRCS_VECTORIZE += $(SRCDIR)/Shade/TX_Composite.c
SRCS_VECTORIZE += $(SRCDIR)/LocalComponents.c

OBJS_VECTORIZE_AVX512F = $(SRCS_VECTORIZE:%.c=$(BLDDIR)/%_avx512f.o)
OBJS_VECTORIZE_AVX2 = $(SRCS_VECTORIZE:%.c=$(BLDDIR)/%_avx2.o)
OBJS_VECTORIZE_SSE2 = $(SRCS_VECTORIZE:%.c=$(BLDDIR)/%_sse2.o)
OBJS_VECTORIZE_SVE = $(SRCS_VECTORIZE:%.c=$(BLDDIR)/%_sve.o)
OBJS_VECTORIZE_NEON = $(SRCS_VECTORIZE:%.c=$(BLDDIR)/%_neon.o)
OBJS_VECTORIZE_RVV = $(SRCS_VECTORIZE:%.c=$(BLDDIR)/%_rvv.o)

DEPS_VECTORIZE_AVX512F = $(SRCS_VECTORIZE:%.c=$(BLDDIR)/%_avx512f.d)
DEPS_VECTORIZE_AVX2 = $(SRCS_VECTORIZE:%.c=$(BLDDIR)/%_avx2.d)
DEPS_VECTORIZE_SSE2 = $(SRCS_VECTORIZE:%.c=$(BLDDIR)/%_sse2.d)
DEPS_VECTORIZE_SVE = $(SRCS_VECTORIZE:%.c=$(BLDDIR)/%_sve.d)
DEPS_VECTORIZE_NEON = $(SRCS_VECTORIZE:%.c=$(BLDDIR)/%_neon.d)
DEPS_VECTORIZE_RVV = $(SRCS_VECTORIZE:%.c=$(BLDDIR)/%_rvv.d)

PREDEFINED_MACROS := $(shell $(CC) $(CFLAGS) $(OPTFLAGS) -E -dM - < /dev/null)

TARGET_ARCH = $(firstword $(if $(findstring __x86_64__,$(PREDEFINED_MACROS)),x86_64)   \
                          $(if $(findstring __i386__,$(PREDEFINED_MACROS)),i386)       \
                          $(if $(findstring __aarch64__,$(PREDEFINED_MACROS)),aarch64) \
                          $(if $(findstring __arm__,$(PREDEFINED_MACROS)),arm)         \
                          $(if $(findstring __riscv,$(PREDEFINED_MACROS)),riscv)       \
                          $(if $(findstring __wasm__,$(PREDEFINED_MACROS)),wasm))

ifeq ($(TARGET_ARCH),x86_64)
POSSIBLE_SIMD_EXTENSIONS = AVX512F AVX2
endif

ifeq ($(TARGET_ARCH),i386)
POSSIBLE_SIMD_EXTENSIONS = SSE2
endif

ifeq ($(TARGET_ARCH),aarch64)
POSSIBLE_SIMD_EXTENSIONS = SVE
endif

ifeq ($(TARGET_ARCH),arm)
POSSIBLE_SIMD_EXTENSIONS = NEON
# On 32-bit ARM, we need to enable the FPU for vectorized objects while respecting the floating-point calling convention
ARM_VECTORIZATION_FLOAT_ABI = $(if $(findstring __ARM_PCS_VFP,$(PREDEFINED_MACROS)),hard,softfp)
endif

ifeq ($(TARGET_ARCH),riscv)
POSSIBLE_SIMD_EXTENSIONS = RVV
endif

AVAILABLE_SIMD_EXTENSIONS = $(if $(findstring __AVX512F__,$(PREDEFINED_MACROS)),AVX512F)           \
                            $(if $(findstring __AVX2__,$(PREDEFINED_MACROS)),AVX2)                 \
                            $(if $(findstring __SSE2__,$(PREDEFINED_MACROS)),SSE2)                 \
                            $(if $(findstring __ARM_FEATURE_SVE,$(PREDEFINED_MACROS)),SVE)         \
                            $(if $(findstring __ARM_NEON,$(PREDEFINED_MACROS)),NEON)               \
                            $(if $(findstring __riscv_v ,$(PREDEFINED_MACROS)),RVV)                \
                            $(if $(findstring __wasm_relaxed_simd__,$(PREDEFINED_MACROS)),SIMD128)

BASE_SIMD_EXTENSION = $(firstword $(AVAILABLE_SIMD_EXTENSIONS))
SIMD_VARIANTS = $(filter-out $(AVAILABLE_SIMD_EXTENSIONS),$(POSSIBLE_SIMD_EXTENSIONS))

.PHONY: all
all: buildinfo $(BIN)

.PHONY: buildinfo
buildinfo:
	$(info Target architecture: $(firstword $(TARGET_ARCH) unknown))
	$(info Build profile: $(BUILD))
	$(info Base SIMD extension: $(firstword $(BASE_SIMD_EXTENSION) none))
ifeq ($(VECTORIZATION),dynamic)
	$(info Configured with dynamic dispatch vectorization)
	$(info Object variants will be built for the following SIMD extensions: $(SIMD_VARIANTS))
else
ifeq ($(VECTORIZATION),static)
	$(info Configured with static dispatch vectorization)
endif
endif

$(BIN): $(OBJS_VECTORIZE) $(OBJS) $(BLDDIR)/gamma.o
	$(putprog)
	@$(CC) $^ $(OPTFLAGS) $(LDFLAGS) -o $@
	@printf 'Built target $@\e[K\n'

$(OBJS): $(BLDDIR)/%.o: %.c
	$(putprog)
	@mkdir -p $(dir $@)
	@$(CC) $(CFLAGS) $(OPTFLAGS) $(DEPFLAGS) $(BASE_VECTORIZATION_FLAGS) -c $< -o $@

$(OBJS_VECTORIZE_AVX512F): $(BLDDIR)/%_avx512f.o: %.c
	$(putprog)
	@mkdir -p $(dir $@)
	@$(CC) $(CFLAGS) $(OPTFLAGS) $(DEPFLAGS) -mavx512f -DSD_DISPATCH_DYNAMIC -DSD_SRC_VARIANT -c $< -o $@

$(OBJS_VECTORIZE_AVX2): $(BLDDIR)/%_avx2.o: %.c
	$(putprog)
	@mkdir -p $(dir $@)
	@$(CC) $(CFLAGS) $(OPTFLAGS) $(DEPFLAGS) -mavx2 -mfma -DSD_DISPATCH_DYNAMIC -DSD_SRC_VARIANT -c $< -o $@

$(OBJS_VECTORIZE_SSE2): $(BLDDIR)/%_sse2.o: %.c
	$(putprog)
	@mkdir -p $(dir $@)
	@$(CC) $(CFLAGS) $(OPTFLAGS) $(DEPFLAGS) -msse2 -DSD_DISPATCH_DYNAMIC -DSD_SRC_VARIANT -c $< -o $@

$(OBJS_VECTORIZE_SVE): $(BLDDIR)/%_sve.o: %.c
	$(putprog)
	@mkdir -p $(dir $@)
	@$(CC) $(CFLAGS) $(OPTFLAGS) $(DEPFLAGS) -march=armv8-a+sve -DSD_DISPATCH_DYNAMIC -DSD_SRC_VARIANT -c $< -o $@

$(OBJS_VECTORIZE_NEON): $(BLDDIR)/%_neon.o: %.c
	$(putprog)
	@mkdir -p $(dir $@)
	@$(CC) $(CFLAGS) $(OPTFLAGS) $(DEPFLAGS) -march=armv7 -mfloat-abi=$(ARM_VECTORIZATION_FLOAT_ABI) -DSD_DISPATCH_DYNAMIC -DSD_SRC_VARIANT -c $< -o $@

$(OBJS_VECTORIZE_RVV): $(BLDDIR)/%_rvv.o: %.c
	$(putprog)
	@mkdir -p $(dir $@)
	@$(CC) $(CFLAGS) $(OPTFLAGS) $(DEPFLAGS) -march=rv64gcv -DSD_DISPATCH_DYNAMIC -DSD_SRC_VARIANT -c $< -o $@

$(BLDDIR)/gamma.o: $(BLDDIR)/gamma.c
	$(putprog)
	@mkdir -p $(BLDDIR)
	@$(CC) -c $< -o $@

$(BLDDIR)/gamma.c: scripts/gengamma.c
	$(putprog)
	@mkdir -p $(BLDDIR)
	@cc $< -lm -o $(BLDDIR)/gengamma
	@$(BLDDIR)/gengamma > $@

.PHONY: clean
clean:
	find $(BLDBASE) -type f -exec rm -f {} +
	rm -f $(BIN) $(if $(EMSCRIPTEN),$(BIN:%.html=%.js) $(BIN:%.html=%.wasm))

-include $(DEPS_VECTORIZE) $(DEPS)
