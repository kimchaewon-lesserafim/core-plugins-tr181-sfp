default: install
EXEC = tr181-sfpmgr

all: create_platform_links
	$(MAKE) -C src
	$(MAKE) -C mod-sfp-llapi-dummy/src all
	$(MAKE) -C mod-sfp-discovery-dummy/src all

src-y = $(wildcard *.c)
obj-y = $(src-y:.c=.o)

install: all

.PHONY : create_platform_links

