SHELL	=	/bin/sh

#
# As you can see, a macro definition consists of the macro name
# (underscores are permissible), an equals sign, and a value.  By
# convention, macro names are always written in all-uppercase.  Make
# ignores whitespace around the equals sign, so that you can format
# your definition nicely.  Once it sees a printing character, however,
# it assigns the rest of the line to the macro, including blanks.  So,
# for example, you can specify several options to the C++ compiler in
# CXXFLAGS:
#
CXXFLAGS =	-ggdb -Wall # -DWITH_DMALLOC=1 #-fguiding-decls #-pedantic
LDFLAGS  =      -lbz2  #-ldmalloc
#
# After defining the "standard" macros, it is often useful to define
# helper macros.  For example:
#
OBJECTS = rcmodel.o prefix.o route.o path.o interface.o #dmalloc_new.o

#
# The macro above defines the "object" files that will be part of the
# final program.  Here, there are two files, matrix_test.o and
# matrix.o, as given in the assignment.  Note that we don't specify
# the source files here.  Make is smart enough to find them on its
# own.
#

#
# Now we are ready to give "rules" for building the program.  By
# convention, the first rule is named "all", and it tells make how to
# build everything in the directory.  If you just type "make" with no
# arguments, it will execute the first rule it finds, so "make" is the
# same as "make all" -- compile everything.
#

all:	rcmodel

#
# The rule above is a very simple one: it simply says that to make
# "all", you should make "matrix_test".  Now we tell make how to
# do that.  This time, there are two pieces.  First, we say that
# matrix_test should be built whenever one of the object files
# changes.  Then we tell make exactly how to build matrix_test.
# $(CXX) is a built-in macro that is set to the C++ compiler.  $(xxx)
# is the way you get at the value of a macro named "xxx".
#
rcmodel:	$(OBJECTS)
		$(CXX) $(CXXFLAGS) -o rcmodel $(OBJECTS) $(LDFLAGS)

#
# We are almost done.  The only thing remaining is to tell make about
# the relationships between source files and header files.  That way,
# if you change a source or header file, make will know what needs to
# be recompiled.
#

rcmodel.o:	rcmodel.cc redblack.h redblack.tcc route.h path.h interface.h

prefix.o:	prefix.h prefix.cc doublelist.h abstractlist.h node.h \
		abstractlist.icc doublelist.icc node.icc

path.o:		path.cc path.h

route.o:	route.cc route.h

interface.o:	interface.cc interface.h path.h

dmalloc_new.o:	dmalloc_new.cc dmalloc_new.h

clean:		
		rm -f rcmodel rcmodel.o as.o prefix.o path.o route.o core.*
