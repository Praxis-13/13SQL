CXX := g++
CXXFLAGS = -Wall -Wextra -Werror -I../../include/pager

SOURCE := main.cpp ../../backend/pager/pager.cpp
NAME := pager

all:
	@echo "compiling..."
	$(CXX) $(CXXFLAGS) $(SOURCE) -o $(NAME)
	@echo "Done"

clean:
	rm -f $(NAME)
