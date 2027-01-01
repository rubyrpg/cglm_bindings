# frozen_string_literal: true

RSpec.describe CGLM::Vec2 do
  let(:a) { described_class[1.0, 2.0] }
  let(:b) { described_class[4.0, 6.0] }

  describe "construction and access" do
    it "constructs from components, array and another Vec2" do
      expect(described_class.new(1, 2).to_a).to eq([1.0, 2.0])
      expect(described_class.new([1, 2]).to_a).to eq([1.0, 2.0])
      expect(described_class.new(a).to_a).to eq([1.0, 2.0])
      expect(described_class.new.to_a).to eq([0.0, 0.0])
      expect(described_class.zero.to_a).to eq([0.0, 0.0])
      expect(described_class.one.to_a).to eq([1.0, 1.0])
    end

    it "reads and writes components" do
      v = described_class.zero
      expect(v.x).to eq(0.0)
      expect(v.y).to eq(0.0)
      v.x = 3
      v.y = 4
      expect(v.to_a).to eq([3.0, 4.0])
      expect(v[0]).to eq(3.0)
      expect(v[-1]).to eq(4.0)
      v[1] = 5
      expect(v.to_a).to eq([3.0, 5.0])
    end

    it "raises on out-of-range indexing" do
      expect { a[2] }.to raise_error(IndexError)
      expect { a[2] = 1 }.to raise_error(IndexError)
    end

    it "duplicates without sharing storage" do
      copy = a.dup
      copy.x = 99
      expect(a.to_a).to eq([1.0, 2.0])
      expect(copy.to_a).to eq([99.0, 2.0])
    end
  end

  describe "arithmetic" do
    it "adds, subtracts, scales and negates" do
      expect_vec(a + b, [5.0, 8.0])
      expect_vec(a - b, [-3.0, -4.0])
      expect_vec(a * 3, [3.0, 6.0])
      expect_vec(3 * a, [3.0, 6.0])
      expect_vec(0.5 * a, [0.5, 1.0])
      expect_vec(a / 2, [0.5, 1.0])
      expect_vec(-a, [-1.0, -2.0])
      expect_vec(a.mul(b), [4.0, 12.0])
    end

    it "supports in-place operations" do
      v = a.dup
      expect(v.add!(b)).to equal(v)
      expect(v.to_a).to eq([5.0, 8.0])
      v.sub!(b)
      expect(v.to_a).to eq([1.0, 2.0])
      v.mul!(b)
      expect(v.to_a).to eq([4.0, 12.0])
      v.scale!(0.5)
      expect(v.to_a).to eq([2.0, 6.0])
    end
  end

  describe "vector math" do
    it "computes dot, cross, length and distance" do
      expect(a.dot(b)).to be_within(1e-5).of(16.0)
      expect(a.cross(b)).to be_within(1e-5).of(-2.0)
      expect(a.length).to be_within(1e-5).of(Math.sqrt(5.0))
      expect(a.magnitude).to be_within(1e-5).of(Math.sqrt(5.0))
      expect(a.length_squared).to be_within(1e-5).of(5.0)
      expect(a.distance(b)).to be_within(1e-5).of(5.0)
      expect(a.distance_squared(b)).to be_within(1e-5).of(25.0)
    end

    it "normalizes" do
      n = a.normalize
      expect(n.length).to be_within(1e-5).of(1.0)
      expect_vec(n, [1.0 / Math.sqrt(5.0), 2.0 / Math.sqrt(5.0)])

      v = a.dup
      expect(v.normalize!).to equal(v)
      expect(v.length).to be_within(1e-5).of(1.0)
    end

    it "lerps" do
      expect_vec(a.lerp(b, 0.5), [2.5, 4.0])
    end
  end

  describe "comparison, hashing and serialization" do
    it "compares by value" do
      expect(described_class[1, 2]).to eq(a)
      expect(described_class[1, 2]).to eql(a)
      expect(described_class[1, 2].hash).to eq(a.hash)
      expect(a).not_to eq(b)
      expect(a == [1.0, 2.0]).to be(false)
    end

    it "inspects readably" do
      expect(a.inspect).to include("CGLM::Vec2")
      expect(a.inspect).to include("1")
    end

    it "exposes raw float32 bytes and can write into a buffer" do
      bytes = a.to_bytes
      expect(bytes.bytesize).to eq(8)
      expect(bytes.unpack("F*")).to eq([1.0, 2.0])

      buffer = "\0" * 12
      expect(a.write_into(buffer, 4)).to equal(buffer)
      expect(buffer[4, 8].unpack("F*")).to eq([1.0, 2.0])
      expect(buffer[0, 4]).to eq("\0\0\0\0")
    end

    it "validates the write target" do
      expect { a.write_into("\0" * 4) }.to raise_error(IndexError)
      expect { a.write_into(+"\0" * 8) }.not_to raise_error
      expect { a.write_into(("\0" * 8).freeze) }.to raise_error(FrozenError)
      expect { a.write_into(+"\0" * 8, -1) }.to raise_error(IndexError)
    end
  end

  describe "type safety" do
    it "rejects non-numeric components and non-Vec2 operands" do
      expect { described_class.new("a", 1) }.to raise_error(TypeError)
      expect { a + [1, 1] }.to raise_error(TypeError)
      expect { a.dot(1) }.to raise_error(TypeError)
      expect { 2 + a }.to raise_error(TypeError)
      expect { 2 - a }.to raise_error(TypeError)
      expect { 2 / a }.to raise_error(TypeError)
      expect { a.coerce("x") }.to raise_error(TypeError)
    end
  end
end
