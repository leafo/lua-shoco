local ok, shoco_or_err = pcall(require, "shoco")
local shoco = ok and shoco_or_err or nil
local load_err = ok and nil or shoco_or_err

describe("shoco bindings", function()
  if not shoco then
    pending("Unable to require 'shoco': " .. tostring(load_err))
    return
  end

  it("round-trip encodes ASCII strings", function()
    local source = "the quick brown fox jumps over the lazy dog"
    local compressed = shoco.compress(source)
    assert(#compressed < #source, "compressed should be smaller")
    assert.is_string(compressed)
    local restored = shoco.decompress(compressed)
    assert.equals(source, restored)
  end)

  it("handles strings that contain bytes >= 0x80", function()
    local source = "piñata 🎉 — Привет"
    local compressed = shoco.compress(source)
    local restored = shoco.decompress(compressed)
    assert.equals(source, restored)
  end)

  it("resizes buffers while decompressing when hint is too small", function()
    local source = ("lorem "):rep(20)
    local compressed = shoco.compress(source)
    -- intentionally pass a hint that is too small to ensure growth path runs
    local restored = shoco.decompress(compressed, 4)
    assert.equals(source, restored)
  end)
end)
