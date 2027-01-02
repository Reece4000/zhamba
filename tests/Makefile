# The tests of all modules, one after the other. They need a C++11 compiler and nothing else. What is given here goes to each:
#   make -j            builds them and runs them
#   make ONLY=clock    those with this in their name
#   make SAN=address,undefined    with sanitizers (or SAN=thread)
run: zhamba antioch
antioch: zhamba
zhamba antioch:
	@$(MAKE) -C $@

clean:
	$(MAKE) -C zhamba clean
	$(MAKE) -C antioch clean

.PHONY: run zhamba antioch clean
