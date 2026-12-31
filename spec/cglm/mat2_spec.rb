# frozen_string_literal: true

RSpec.describe CGLM::Mat2 do
  # Mathematical rows: [[1, 2], [3, 4]] -> columns: [1, 3], [2, 4]
  let(:m) { described_class[[1, 3], [2, 4]] }
  let(:identity_flat) { [1.0, 0.0, 0.0, 1.0] }

  describe "construction and access" do
    it "defaults to identity" do
      expect(described_class.new.to_a).to eq(identity_flat)
      expect(described_class.identity.to_a).to eq(identity_flat)
      expect(described_class.zero.to_a).to eq([0.0, 0.0, 0.0, 0.0])
    end

    it "constructs from nested columns, flat column-major values, and copies" do
      expect(m.to_a).to eq([1.0, 3.0, 2.0, 4.0])
      expect(m.to_columns).to eq([[1.0, 3.0], [2.0, 4.0]])
      expect(described_class[1, 3, 2, 4].to_a).to eq([1.0, 3.0, 2.0, 4.0])
      expect(described_class.new(m).to_a).to eq([1.0, 3.0, 2.0, 4.0])
    end

    it "indexes by column then row, matching OpenGL/CGLM" do
      expect(m[0, 0]).to eq(1.0) # col 0, row 0
      expect(m[0, 1]).to eq(3.0) # col 0, row 1
      expect(m[1, 0]).to eq(2.0) # col 1, row 0
      expect(m[1, 1]).to eq(4.0) # col 1, row 1
      m[0, 1] = 9
      expect(m[0, 1]).to eq(9.0)
      expect { m[2, 0] }.to raise_error(IndexError)
    end

    it "exposes raw column-major float32 data" do
      expect(m.to_a).to eq([1.0, 3.0, 2.0, 4.0])
      expect(m.to_bytes.bytesize).to eq(16)
      expect(m.to_bytes.unpack("F*")).to eq([1.0, 3.0, 2.0, 4.0])
    end
  end

  describe "operations" do
    let(:v) { CGLM::Vec2[5, 6] }

    it "multiplies matrices and vectors with column-vector semantics" do
      expect((m * m).to_a).to eq([7.0, 15.0, 10.0, 22.0])
      expect_vec(m * v, [17.0, 39.0])
    end

    it "multiplies without allocating when given an output matrix" do
      out = described_class.zero
      result = described_class.multiply(m, m, out)
      expect(result).to equal(out)
      expect(out.to_a).to eq([7.0, 15.0, 10.0, 22.0])

      expect(m.dup.multiply!(m).to_a).to eq([7.0, 15.0, 10.0, 22.0])
    end

    it "transposes in place and out of place" do
      expect(m.transpose.to_a).to eq([1.0, 2.0, 3.0, 4.0])
      copy = described_class.new(m)
      copy.transpose!
      expect(copy.to_a).to eq([1.0, 2.0, 3.0, 4.0])
    end

    it "inverts and computes the determinant" do
      expect(m.determinant).to be_within(1e-5).of(-2.0)
      expect(m.det).to be_within(1e-5).of(-2.0)
      inv = m.inverse
      expect_mat((inv * m).to_a, identity_flat)

      copy = described_class.new(m)
      copy.invert!
      expect_mat(copy.to_a, inv.to_a)
    end

    it "compares, hashes, duplicates and writes into buffers" do
      expect(described_class[[1, 3], [2, 4]]).to eq(m)
      expect(described_class[[1, 3], [2, 4]].hash).to eq(m.hash)
      expect(m).not_to eq(described_class.identity)
      expect(m.inspect).to include("CGLM::Mat2")

      copy = m.dup
      copy[0, 0] = 0
      expect(m[0, 0]).to eq(1.0)

      buffer = "\0" * 20
      m.write_into(buffer, 4)
      expect(buffer[4, 16].unpack("F*")).to eq([1.0, 3.0, 2.0, 4.0])
      expect { m.write_into("\0" * 8) }.to raise_error(IndexError)
    end

    it "rejects incompatible operands and bad arrays" do
      expect { m * CGLM::Vec3[1, 2, 3] }.to raise_error(TypeError)
      expect { m * 2 }.to raise_error(TypeError)
      expect { described_class.new([1, 2, 3]) }.to raise_error(ArgumentError)
    end
  end
end
