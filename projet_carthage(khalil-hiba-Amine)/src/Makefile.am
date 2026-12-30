## Process this file with automake to produce Makefile.in

INCLUDES = \
-DPACKAGE_DATA_DIR=\""$(datadir)"\" \
-DPACKAGE_LOCALE_DIR=\""$(prefix)/$(DATADIRNAME)/locale"\" \
@PACKAGE_CFLAGS@

bin_PROGRAMS = projet

projet_SOURCES = \
	main.c \
	support.c support.h \
	interface.c interface.h \
	callbacks.c callbacks.h \
	auth.c auth.h \
	passager.c passager.h \
	gestion_vols.c gestion_vols.h \
	gestion_avions.c gestion_avions.h \
	GestionAvion.c GestionAvion.h \
	navigation.c navigation.h \
	fond.c fond.h

projet_LDADD = @PACKAGE_LIBS@ $(INTLLIBS)
