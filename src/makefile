# Target
APP = tr181-sfpmgr
SOURCES = sfpmgr_main.c sfpmgr_method.c sfpmgr_utils.c sfpmgr_polldiag.c sfpmgr_ethtool.c sfpmgr_gpio.c sfpmgr_params.c optical_methods.c optical_if_detect.c sfpmgr_mod.c
OBJDIR = sfpmgr_main.o sfpmgr_method.o sfpmgr_utils.o sfpmgr_polldiag.o sfpmgr_ethtool.o sfpmgr_gpio.o sfpmgr_params.o optical_methods.o optical_if_detect.o sfpmgr_mod.o
# directories
OUTPUTDIR = ../output

SRCDIR = .
INCDIR_PRIV = ../include_priv ../include
INCDIRS = $(INCDIR_PRIV) $(if $(STAGINGDIR), $(STAGINGDIR)/include) $(if $(STAGINGDIR), $(STAGINGDIR)/usr/include)
STAGING_LIBDIR = $(if $(STAGING_DIR), -L$(STAGING_DIR)/lib) $(if $(STAGING_DIR), -L$(STAGING_DIR)/usr/lib)
CFLAGS += $(addprefix -I ,$(INCDIRS)) -DSAHTRACES_ENABLED -DSAHTRACES_LEVEL=500
LDFLAGS += $(STAGING_LIBDIR)

# TARGETS
TARGET_SO = $(OUTPUTDIR)/$(APP).so
LDFLAGS += -shared -fPIC -L$(STAGING_DIR)/usr/lib -L$(STAGING_DIR)/lib \
		-lamxc -lamxp -lamxd -lamxb -lamxo -lamxm -lamxt -lamxj -lamxs -lamxa -lubus -lubox -lpthread -lsahtrace

# targets
all: install

$(TARGET_SO): $(OBJDIR) | $(OUTPUTDIR)
		echo "compiling"
		$(CC) $(CFLAGS) -Wl,-soname,$(APP).so -o $@ $(OBJDIR) $(LDFLAGS)

$(OUTPUTDIR):
		mkdir -p $@

clean:
		rm -rf $(OUTPUTDIR)

install: $(TARGET_SO) | dir
		@echo "installing sfp manager odl files"
		install ../odl/tr181-sfpmgr.odl ../odl/tr181-sfpmgr_definition.odl $(INSTALL_DIR)/etc/amx/tr181-sfpmgr
		install ../odl/tr181-optical*.odl $(INSTALL_DIR)/etc/amx/tr181-sfpmgr
		install $(OUTPUTDIR)/tr181-sfpmgr.so $(INSTALL_DIR)/usr/lib/amx/tr181-sfpmgr
		ln -sf /usr/bin/amxrt $(INSTALL_DIR)/usr/bin/tr181-sfpmgr

dir:
		@echo "dir creation as tr181-sfpmgr"
		mkdir -p $(INSTALL_DIR)/etc/amx/tr181-sfpmgr
		mkdir -p $(INSTALL_DIR)/usr/lib/amx/tr181-sfpmgr
		mkdir -p $(INSTALL_DIR)/usr/bin

uninstall:
		rm -rf /etc/amx/tr181-sfpmgr
		rm -rf /usr/lib/amx/tr181-sfpmgr
		rm -f /usr/bin/tr181-sfpmgr
