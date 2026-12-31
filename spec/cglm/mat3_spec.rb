# frozen_string_literal: true

RSpec.describe CGLM::Mat3 do
  # Mathematical rows: [[1, 2, 3], [0, 1, 4], [5, 6, 0]]
  let(:m) { described_class[[1, 0, 5], [2, 1, 6], [3, 4, 0]] }
  let(:identity_flat) { [1.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 1.0] }

  describe "construction and access" do
    it "defaults to identity and supports columns, flat values and copies" do
      expect(described_class.new.to_a).to eq(identity_flat)
      expect(described_class.identity.to_a).to eq(identity_flat)
      expect(described_class.zero.to_a).to eq(Array.new(9, 0.0))
      expect(m.to_a).to eq([1.0, 0.0, 5.0, 2.0, 1.0, 6.0, 3.0, 4.0, 0.0])
      expect(m.to_columns).to eq([[1.0, 0.0, 5.0], [2.0, 1.0, 6.0], [3.0, 4.0, 0.0]])
      expect(described_class[1, 0, 5, 2, 1, 6, 3, 4, 0].to_a).to eq(m.to_a)
      expect(described_class.new(m).to_a).to eq(m.to_a)
    end

    it "indexes by row then column and stores column-major bytes" do
      expect(m[0, 0]).to eq(1.0)
      expect(m[1, 0]).to eq(0.0)
      expect(m[2, 0]).to eq(5.0)
      expect(m[2, 1]).to eq(6.0)
      m[2, 1] = 7
      expect(m[2, 1]).to eq(7.0)
      expect { m[3, 0] }.to raise_error(IndexError)

      identity = described_class.identity
      expect(identity.to_bytes.bytesize).to eq(36)
      expect(identity.to_bytes.unpack("F*")).to eq(identity_flat)
    end
  end

  describe "operations" do
    it "multiplies matrices and vectors" do
      v = CGLM::Vec3[1, 2, 3]
      expect((m * m).to_a).to eq([16.0, 20.0, 5.0, 22.0, 25.0, 16.0, 11.0, 4.0, 39.0])
      expect_vec(m * v, [14.0, 14.0, 17.0])
    end

    it "writes products into a supplied output matrix and supports in-place multiply" do
      out = described_class.zero
      result = described_class.multiply(m, m, out)
      expect(result).to equal(out)
      expect(out.to_a).to eq([16.0, 20.0, 5.0, 22.0, 25.0, 16.0, 11.0, 4.0, 39.0])
      expect(m.dup.multiply!(m).to_a).to eq(out.to_a)
    end

    it "transposes and inverts" do
      expect(m.transpose.to_a).to eq([1.0, 2.0, 3.0, 0.0, 1.0, 4.0, 5.0, 6.0, 0.0])
      copy = described_class.new(m)
      copy.transpose!
      expect(copy.to_a).to eq([1.0, 2.0, 3.0, 0.0, 1.0, 4.0, 5.0, 6.0, 0.0])

      expect(m.determinant).to be_within(1e-4).of(1.0)
      inv = m.inverse
      expect_mat((inv * m).to_a, identity_flat)
      copy = described_class.new(m)
      copy.invert!
      expect_mat(copy.to_a, inv.to_a)
    end

    it "converts to and from quaternions" do
      q = CGLM::Quat.from_axis_angle(CGLM::Vec3[0, 0, 1], Math::PI / 2)
      rotation = described_class.from_quat(q)
      expect_vec(rotation * CGLM::Vec3[1, 0, 0], [0, 1, 0])
      expect(rotation.to_a).to eq(q.to_mat3.to_a)
      expect(CGLM::Mat3.identity.to_quat.same_rotation?(CGLM::Quat.identity)).to be(true)
    end

    it "compares, hashes and writes bytes" do
      expect(described_class.new(m)).to eq(m)
      expect(described_class.new(m).hash).to eq(m.hash)
      buffer = "\0" * 36
      m.write_into(buffer)
      expect(buffer.unpack("F*")).to eq(m.to_a)
      expect { m * CGLM::Vec2[1, 2] }.to raise_error(TypeError)
    end
  end
end
