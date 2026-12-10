# Set paths
JUKEBOX_SDK_DIR = ../../SDK4
INTERMEDIATE_DIR = Intermediate-llvm/Deployment/64

# Set project info
TARGET := BHLF
PRODUCT_ID := se.propellerheads.$(TARGET)

# Add directories here
SOURCE_DIRS := .
SOURCE_DIRS += $(JUKEBOX_SDK_DIR)/Tools/Libs/Jukebox/ShimABI

# Parse directories
SOURCES := $(wildcard $(addsuffix /*.c*,$(SOURCE_DIRS)))
OBJECTS := $(SOURCES:%.c=%.o.bc)
OBJECTS := $(addprefix $(INTERMEDIATE_DIR)/,$(notdir $(OBJECTS)))

# Create intermediate directory
MKDIR_INTERMEDIATE_DIR := $(shell mkdir -p $(INTERMEDIATE_DIR))

# Define clang command
CLANG := $(JUKEBOX_SDK_DIR)/Tools/LLVM/Mac/bin/clang
CLANG_FLAGS := -ccdsp -fno-builtin -fcxx-exceptions -ffreestanding -target-cpu phdsp64 -O2 -std=c++17
CLANG_DEFINES := -DJUKEBOX_SDK=1 -DNDEBUG=1
CLANG_INCLUDES := -I$(JUKEBOX_SDK_DIR)/Tools/Libs/Jukebox/ShimABI -I$(JUKEBOX_SDK_DIR)/API -I$(JUKEBOX_SDK_DIR)/Tools/LLVM/Jukebox/libc/include -I$(JUKEBOX_SDK_DIR)/Tools/LLVM/Jukebox/libcxx/include
CLANG_WARNINGS := -Wall -Wuninitialized -Werror=uninitialized

# Define opt command
OPT := $(JUKEBOX_SDK_DIR)/Tools/LLVM/Mac/bin/opt
OPT_FLAGS_1 := -ph-disable-globals
OPT_FLAGS_2 := -disable-simplify-libcalls -insert-timeout-checks -ph-timeout-ch=1000 -ph-timeout-cll=100 -strip

# Define llvm-link command
LLVM-LINK := $(JUKEBOX_SDK_DIR)/Tools/LLVM/Mac/bin/llvm-link

# Define llc command
LLC := $(JUKEBOX_SDK_DIR)/Tools/LLVM/Mac/bin/llc
LLC_FLAGS := -mtriple=x86_64-apple-darwin9.0.0 -march=x86-64 -mcpu=x86-64 -mattr=+sse3 -relocation-model=pic -static-init-in-data -O0 -filetype=obj

# Define ld command
LD := ld
LD_FLAGS := -undefined dynamic_lookup -dead_strip -dylib -macosx_version_min 10.7 -keep_private_externs
LD_EXPORTS := -exported_symbol _JukeboxExport_InitializeDLL -exported_symbol _JukeboxExport_CreateNativeObject -exported_symbol _JukeboxExport_RenderRealtime
LD_OBJS := $(INTERMEDIATE_DIR)/crtbegin.o $(INTERMEDIATE_DIR)/$(TARGET)_static_libraryInst.obj $(INTERMEDIATE_DIR)/crtend.o
LD_LIBS := $(JUKEBOX_SDK_DIR)/Tools/Libs/RackExtensionWrapper/Mac/Deployment/libRackExtWrapperLib.a $(JUKEBOX_SDK_DIR)/Tools/LLVM/Mac/lib/libclang_rt.osx.a

# Define nm command
NM := /usr/bin/nm

# Define an object file to source file mapping target
define MAKE_OBJECT_TARGET
$2: $1
	$(CLANG) $(CLANG_FLAGS) $(CLANG_DEFINES) $(CLANG_INCLUDES) $(CLANG_WARNINGS) $1 -o $2
	$(OPT) $(OPT_FLAGS_1) $2 -o=$2.disable-globals
endef

# Define the library target
$(INTERMEDIATE_DIR)/$(TARGET).dylib: $(OBJECTS)
	$(LLVM-LINK) -o=$(INTERMEDIATE_DIR)/$(TARGET)_static_library.bc $(addprefix $(INTERMEDIATE_DIR)/,$(notdir $(OBJECTS))) $(JUKEBOX_SDK_DIR)/Tools/LLVM/Jukebox/libcxx/lib/phdsp64/libcpp.bc $(JUKEBOX_SDK_DIR)/Tools/LLVM/Jukebox/libc/lib/phdsp64/libc.bc
	$(LLC) $(LLC_FLAGS) $(JUKEBOX_SDK_DIR)/Tools/LLVM/Jukebox/libc/lib/phdsp64/crtbegin.o.bc -o $(INTERMEDIATE_DIR)/crtbegin.o
	$(LLC) $(LLC_FLAGS) $(JUKEBOX_SDK_DIR)/Tools/LLVM/Jukebox/libc/lib/phdsp64/crtend.o.bc -o $(INTERMEDIATE_DIR)/crtend.o
	$(OPT) $(OPT_FLAGS_2) $(INTERMEDIATE_DIR)/$(TARGET)_static_library.bc -o=$(INTERMEDIATE_DIR)/$(TARGET)_static_libraryInst.bc
	$(LLC) $(LLC_FLAGS) $(INTERMEDIATE_DIR)/$(TARGET)_static_libraryInst.bc -o $(INTERMEDIATE_DIR)/$(TARGET)_static_libraryInst.obj
	$(LD) $(LD_FLAGS) -o $(INTERMEDIATE_DIR)/$(TARGET).dylib $(LD_EXPORTS) $(LD_OBJS) $(LD_LIBS)
	$(NM) -u $(INTERMEDIATE_DIR)/$(TARGET).dylib
	mkdir -p ~/Library/Application\ Support/Propellerhead\ Software/RackExtensions_Dev/$(TARGET)
	cp -rf $(JUKEBOX_SDK_DIR)/version.txt ~/Library/Application\ Support/Propellerhead\ Software/RackExtensions_Dev/$(TARGET)/version.txt
	cp -rf Resources/* ~/Library/Application\ Support/Propellerhead\ Software/RackExtensions_Dev/$(TARGET)
	cp -rf GUI/Output/* ~/Library/Application\ Support/Propellerhead\ Software/RackExtensions_Dev/$(TARGET)
	cp -rf *.lua ~/Library/Application\ Support/Propellerhead\ Software/RackExtensions_Dev/$(TARGET)
	cp -rf $(INTERMEDIATE_DIR)/$(TARGET).dylib ~/Library/Application\ Support/Propellerhead\ Software/RackExtensions_Dev/$(TARGET)/$(TARGET).dylib
	install_name_tool -id $(PRODUCT_ID) ~/Library/Application\ Support/Propellerhead\ Software/RackExtensions_Dev/$(TARGET)/$(TARGET).dylib

# Create the file targets
$(foreach FILE,$(SOURCES),$(eval $(call MAKE_OBJECT_TARGET,$(FILE),$(addprefix $(INTERMEDIATE_DIR)/,$(notdir $(FILE:%.c=%.o.bc))))))

# Define the main target
all: $(INTERMEDIATE_DIR)/$(TARGET).dylib

# Delete the intermediate files and installation
clean:
	rm -rf Intermediate-llvm
	rm -rf ~/Library/Application\ Support/Propellerhead\ Software/RackExtensions_Dev/$(TARGET)
