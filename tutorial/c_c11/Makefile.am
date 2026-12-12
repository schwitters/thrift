#
# Licensed to the Apache Software Foundation (ASF) under one
# or more contributor license agreements. See the NOTICE file
# distributed with this work for additional information
# regarding copyright ownership. The ASF licenses this file
# to you under the Apache License, Version 2.0 (the
# "License"); you may not use this file except in compliance
# with the License. You may obtain a copy of the License at
#
#   http://www.apache.org/licenses/LICENSE-2.0
#
# Unless required by applicable law or agreed to in writing,
# software distributed under the License is distributed on an
# "AS IS" BASIS, WITHOUT WARRANTIES OR CONDITIONS OF ANY
# KIND, either express or implied. See the License for the
# specific language governing permissions and limitations
# under the License.
#

AUTOMAKE_OPTIONS = subdir-objects serial-tests nostdinc

BUILT_SOURCES = \
	gen-c_c11/tutorial.h

AM_CFLAGS = -g -Wall -Wextra -pedantic $(GCOV_CFLAGS) \
	-I$(top_builddir)/lib/c_c11/src -I$(top_builddir)/lib/c_c11/src/thrift/c_c11/protocol \
	-Igen-c_c11
AM_CPPFLAGS = -I$(top_srcdir)/lib/c_c11/src -I$(top_srcdir)/lib/c_c11/src/thrift/c_c11/protocol \
	-Igen-c_c11
AM_LDFLAGS = $(GCOV_LDFLAGS)

noinst_LTLIBRARIES = \
	libtutorialgenc_c11.la

nodist_libtutorialgenc_c11_la_SOURCES = \
	gen-c_c11/tutorial.h \
	gen-c_c11/tutorial.c

libtutorialgenc_c11_la_LIBADD = \
	$(top_builddir)/lib/c_c11/libthrift_c_99_core.la

libtutorialgenc_c11_la_CFLAGS = \
	$(AM_CFLAGS) -Wno-unused-function

noinst_PROGRAMS = \
	c_c11_server \
	c_c11_client

c_c11_server_SOURCES = \
	c_c11_server.c

c_c11_server_LDADD = \
	libtutorialgenc_c11.la \
	$(top_builddir)/lib/c_c11/libthrift_c_99_core.la

c_c11_client_SOURCES = \
	c_c11_client.c

c_c11_client_LDADD = \
	libtutorialgenc_c11.la \
	$(top_builddir)/lib/c_c11/libthrift_c_99_core.la

gen-c_c11/tutorial.c gen-c_c11/tutorial.h: $(top_srcdir)/tutorial/tutorial.thrift
	$(THRIFT) --gen c_c11 -r $<

clean-local:
	$(RM) -r gen-c_c11

c_c11server: all
	./c_c11_server

c_c11client: all
	./c_c11_client

distdir:
	$(MAKE) $(AM_MAKEFLAGS) distdir-am

EXTRA_DIST = \
	c_c11_server.c \
	c_c11_client.c
