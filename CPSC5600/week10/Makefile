CPPFLAGS = -std=c++11 -Wall -Werror -pedantic -ggdb -O3 -pthread
PROGRAMS = 0_template 1_operator 2_prepare 3_gen 4_tally 5_output

all : $(PROGRAMS)

% : %.cpp
	g++ $(CPPFLAGS) $< -o $@

clean :
	rm -f $(PROGRAMS)
