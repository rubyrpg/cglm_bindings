# frozen_string_literal: true

RSpec.describe CGLM::Vec3 do
  let(:a) { described_class[1.0, 2.0, 3.0] }
  let(:b) { described_class[4.0, 5.0, 6.0] }

  describe "construction and access" do
    it "constructs from components, array and another Vec3" do
      expect(described_class.new(1, 2, 3).to_a).to eq([1.0, 2.0, 3.0])
      expect(described_class.new([1, 2, 3]).to_a).to eq([1.0, 2.0, 3.0])
      expect(described_class.new(a).to_a).to eq([1.0, 2.0, 3.0])
      expect(described_class.new.to_a).to eq([0.0, 0.0, 0.0])
      expect(described_class.new(1).to_a).to eq([1.0, 0.0, 0.0])
      expect(described_class.one.to_a).to eq([1.0, 1.0, 1.0])
    end

    it "reads and writes components" do
      v = described_class.zero
      v.x = 1
      v.y = 2
      v.z = 3
      expect(v.to_a).to eq([1.0, 2.0, 3.0])
      expect(v[0]).to eq(1.0)
      expect(v[-1]).to eq(3.0)
      v[2] = 9
      expect(v.z).to eq(9.0)
    end

    it "raises on invalid arrays, indices and components" do
      expect { described_class.new([1, 2]) }.to raise_error(ArgumentError)
      expect { a[3] }.to raise_error(IndexError)
      expect { a.x = "nope" }.to raise_error(TypeError)
    end
  end

  describe "arithmetic" do
    it "adds, subtracts, scales and negates" do
      expect_vec(a + b, [5.0, 7.0, 9.0])
      expect_vec(a - b, [-3.0, -3.0, -3.0])
      expect_vec(a * 2, [2.0, 4.0, 6.0])
      expect_vec(2 * a, [2.0, 4.0, 6.0])
      expect_vec(1.5 * a, [1.5, 3.0, 4.5])
      expect_vec(a / 2, [0.5, 1.0, 1.5])
      expect_vec(-a, [-1.0, -2.0, -3.0])
      expect_vec(a.mul(b), [4.0, 10.0, 18.0])
    end

    it "supports in-place operations" do
      v = a.dup
      v.add!(b).sub!(described_class[1, 1, 1])
      expect(v.to_a).to eq([4.0, 6.0, 8.0])
      v.mul!(b).scale!(0.5)
      expect(v.to_a).to eq([8.0, 15.0, 24.0])
    end
  end

  describe "vector math" do
    it "computes dot, cross, length and distance" do
      expect(a.dot(b)).to be_within(1e-5).of(32.0)
      expect_vec(a.cross(b), [-3.0, 6.0, -3.0])
      expect(a.length).to be_within(1e-5).of(Math.sqrt(14.0))
      expect(a.length_squared).to be_within(1e-5).of(14.0)
      expect(a.distance(b)).to be_within(1e-5).of(Math.sqrt(27.0))
      expect(a.distance_squared(b)).to be_within(1e-5).of(27.0)
    end

    it "normalizes and lerps" do
      n = a.normalize
      expect(n.length).to be_within(1e-5).of(1.0)
      expect(n.normalize!.length).to be_within(1e-5).of(1.0)
      expect_vec(a.lerp(b, 0.25), [1.75, 2.75, 3.75])
    end
  end

  describe "comparison, hashing and serialization" do
    it "compares by value and hashes consistently" do
      expect(described_class[1, 2, 3]).to eq(a)
      expect(described_class[1, 2, 3].eql?(a)).to be(true)
      expect(described_class[1, 2, 3].hash).to eq(a.hash)
      expect(a).not_to eq(b)
    end

    it "hashes equal zeros and values consistently for Hash keys" do
      positive = described_class[0.0, 1.0, 2.0]
      negative = described_class[-0.0, 1.0, 2.0]
      expect(positive).to eq(negative)
      expect(positive.hash).to eq(negative.hash)
      expect({ positive => :found }[described_class[0.0, 1.0, 2.0]]).to eq(:found)
    end

    it "serializes to arrays and to raw float32 bytes" do
      expect(a.to_a).to eq([1.0, 2.0, 3.0])
      expect(a.to_bytes.bytesize).to eq(12)
      expect(a.to_bytes.unpack("F*")).to eq([1.0, 2.0, 3.0])

      buffer = "\0" * 20
      a.write_into(buffer, 8)
      expect(buffer[8, 12].unpack("F*")).to eq([1.0, 2.0, 3.0])
    end

    it "accepts Integer and Float components" do
      expect(described_class[1, 2.5, Rational(1, 2)].to_a).to eq([1.0, 2.5, 0.5])
    end
  end

  describe "type safety" do
    it "rejects non-numeric operands and unsupported scalar-left operations" do
      expect { a + [1, 2, 3] }.to raise_error(TypeError)
      expect { a * b }.to raise_error(TypeError)
      expect { 2 + a }.to raise_error(TypeError)
      expect { 2 - a }.to raise_error(TypeError)
      expect { 2 / a }.to raise_error(TypeError)
      expect { a.coerce("x") }.to raise_error(TypeError)
    end
  end
end
