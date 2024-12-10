include ../../makefile.inc

# build destination directories
OBJDIR = ../../output
#OBJDIR = ../output/$(MACHINE)

# TARGETS
MODULE = mod-sfp-llapi
TARGET_SO = $(OBJDIR)/$(MODULE).so

# source directories
SRCDIR = ./
INCDIR_PUB =
INCDIR_PRIV = ../include_priv ../../include
INCDIRS = $(INCDIR_PUB) $(INCDIR_PRIV) $(if $(STAGING_DIR), $(STAGING_DIR)/include) $(if $(STAGING_DIR), $(STAGING_DIR)/usr/include)
STAGING_LIBDIR = $(if $(STAGING_DIR), -L$(STAGING_DIR)/lib) $(if $(STAGING_DIR), -L$(STAGING_DIR)/usr/lib)

# files
HEADERS = $(wildcard $(INCDIR_PUB)/$(TARGET_NAME)/*.h)
SOURCES = $(wildcard $(SRCDIR)/*.c)
OBJECTS = $(addprefix $(OBJDIR)/,$(notdir $(SOURCES:.c=.o)))

# compilation and linking flags
CFLAGS += -Wall -Wextra \
          -Wformat=2 -Wshadow -Wwrite-strings -Wredundant-decls \
          -Wmissing-declarations -Wno-attributes -Wno-format-nonliteral \
          -fPIC -g3 $(addprefix -I ,$(INCDIRS)) \
          -DSAHTRACES_ENABLED -DSAHTRACES_LEVEL=500

ifeq ($(CC_NAME),g++)
	CFLAGS += -std=c++2a
else
	CFLAGS += -Wstrict-prototypes -Wold-style-definition -Wnested-externs -std=c11
endif

LDFLAGS += $(STAGING_LIBDIR) -shared -fPIC -L$(STAGING_DIR)/usr/lib -L$(STAGING_DIR)/lib
LDFLAGS += -lamxc -lamxd -lamxp -lamxb -lsahtrace -lamxm


# targets
all: $(TARGET_SO) $(TARGET_A)

$(TARGET_SO): $(OBJECTS)
	$(CC) -Wl,-soname,$(MODULE).so -o $@ $(OBJECTS) $(LDFLAGS)

$(TARGET_A): $(OBJECTS)
	$(AR) rcs $(@) $^

-include $(OBJECTS:.o=.d)

$(OBJDIR)/%.o: $(SRCDIR)/%.c | $(OBJDIR)/
	$(CC) $(CFLAGS) -c -o $@ $<
	@$(CC) $(CFLAGS) -MM -MP -MT '$(@) $(@:.o=.d)' -MF $(@:.o=.d) $(<)

$(OBJDIR)/:
	mkdir -p $(OBJDIR)

install: $(TARGET_SO)
	install $(OBJDIR)/mod-sfp-llapi.so $(INSTALL_DIR)/usr/lib/amx/tr181-sfpmgr/mod-sfp-llapi.so


clean:
	rm -rf ../output/ ../$(MODULE)-*.* ../$(MODULE)_*.*

.PHONY: all clean

