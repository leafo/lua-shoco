LUAROCKS ?= luarocks

.PHONY: build test

test: build
	busted

build:
	$(LUAROCKS) --lua-version=5.1 make --local lua-shoco-dev-1.rockspec
