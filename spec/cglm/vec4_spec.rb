# frozen_string_literal: true

RSpec.describe CGLM::Vec4 do
  let(:a) { described_class[1.0, 2.0, 3.0, 4.0] }
  let(:b) { described_class[5.0, 6.0, 7.0, 8.0] }

  it "constructs and accesses components" do
    expect(described_class.new(1, 2, 3, 4).to_a).to eq([1.0, 2.0, 3.0, 4.0])
    expect(described_class.new([1, 2, 3, 4]).to_a).to eq([1.0, 2.0, 3.0, 4.0])
    expect(described_class.new(a).to_a).to eq([1.0, 2.0, 3.0, 4.0])
    expect(described_class.zero.to_a).to eq([0.0, 0.0, 0.0, 0.0])
    expect(described_class.new(1, 2).to_a).to eq([1.0, 2.0, 0.0, 0.0])

    v = described_class.zero
    v.w = 1
    v.z = 2
    v[0] = 3
    v[1] = 4
    expect(v.to_a).to eq([3.0, 4.0, 2.0, 1.0])
    expect(v.w).to eq(1.0)
  end

  it "supports arithmetic" do
    expect_vec(a + b, [6.0, 8.0, 10.0, 12.0])
    expect_vec(a - b, [-4.0, -4.0, -4.0, -4.0])
    expect_vec(a * 2, [2.0, 4.0, 6.0, 8.0])
    expect_vec(2 * a, [2.0, 4.0, 6.0, 8.0])
    expect_vec(0.5 * a, [0.5, 1.0, 1.5, 2.0])
    expect_vec(a / 2, [0.5, 1.0, 1.5, 2.0])
    expect_vec(-a, [-1.0, -2.0, -3.0, -4.0])
    expect_vec(a.mul(b), [5.0, 12.0, 21.0, 32.0])
    expect(a.dot(b)).to be_within(1e-5).of(70.0)
    expect(a.length_squared).to be_within(1e-5).of(30.0)
  end

  it "supports in-place operations and normalization" do
    v = a.dup
    v.add!(b).sub!(b).scale!(2)
    expect(v.to_a).to eq([2.0, 4.0, 6.0, 8.0])
    v.normalize!
    expect(v.length).to be_within(1e-5).of(1.0)
    expect(a.normalize.length).to be_within(1e-5).of(1.0)
    expect_vec(a.lerp(b, 0.5), [3.0, 4.0, 5.0, 6.0])
    expect(a.distance(b)).to be_within(1e-5).of(Math.sqrt(64.0))
  end

  it "compares, hashes, duplicates and serializes" do
    expect(described_class[1, 2, 3, 4]).to eq(a)
    expect(described_class[1, 2, 3, 4].hash).to eq(a.hash)
    expect(a).not_to eq(b)

    copy = a.dup
    copy.w = 99
    expect(a.w).to eq(4.0)

    expect(a.to_bytes.bytesize).to eq(16)
    expect(a.to_bytes.unpack("F*")).to eq([1.0, 2.0, 3.0, 4.0])
    buffer = "\0" * 16
    a.write_into(buffer)
    expect(buffer.unpack("F*")).to eq([1.0, 2.0, 3.0, 4.0])
  end

  it "rejects bad indices and wrong operand types" do
    expect { a[4] }.to raise_error(IndexError)
    expect { a * b }.to raise_error(TypeError)
    expect { a + [1, 2, 3, 4] }.to raise_error(TypeError)
    expect { 2 + a }.to raise_error(TypeError)
    expect { 2 - a }.to raise_error(TypeError)
    expect { 2 / a }.to raise_error(TypeError)
  end
end
