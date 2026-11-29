NAME := scop

CXX := c++
CXXFLAGS := -std=c++20 -Wall -Wextra -Werror -MMD -MP

SRCDIR := srcs
INCDIR := includes
OBJDIR := objs

SRCS := $(wildcard $(SRCDIR)/*.cpp)
OBJS := $(patsubst $(SRCDIR)/%.cpp,$(OBJDIR)/%.o,$(SRCS))
DEPS := $(OBJS:.o=.d)

ifeq ($(shell uname), Darwin)
    INCLUDES := -I$(INCDIR) $(shell pkg-config --cflags glfw3)
    LIBS     := $(shell pkg-config --libs glfw3) -framework OpenGL -framework Cocoa -framework IOKit -framework CoreVideo
else
    INCLUDES := -I$(INCDIR)
    LIBS     := $(shell pkg-config --libs --static glfw3)
endif

SUDO := $(if $(filter 0,$(shell id -u)),,sudo)

all: $(NAME)

$(NAME): $(OBJS)
	$(CXX) -o $@ $^ $(LIBS)

$(OBJDIR)/%.o: $(SRCDIR)/%.cpp
	@mkdir -p $(OBJDIR)
	$(CXX) $(CXXFLAGS) $(INCLUDES) -o $@ -c $<

ifeq ($(shell uname), Darwin)
install:
	brew install glfw
else
install:
	@echo "Installing system dependencies..."
	$(SUDO) apt update
	$(SUDO) apt install -y \
		build-essential \
		pkg-config \
		xorg-dev \
		libgl1-mesa-dev \
		libglfw3-dev
endif

clean:
	rm -rf $(OBJDIR)

fclean: clean
	rm -f $(NAME)

re:
	$(MAKE) fclean
	$(MAKE) all

-include $(DEPS)

.PHONY: all clean fclean re install
