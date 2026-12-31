# frozen_string_literal: true

RSpec.describe CGLM::Quat do
  let(:identity) { described_class.identity }
  let(:z90) { described_class.from_axis_angle(CGLM::Vec3[0, 0, 1], Math::PI / 2) }

  describe "construction and access" do
    it "defaults to identity and constructs from components, arrays, copies and [x, y, z, w]" do
      expect(identity.to_a).to eq([0.0, 0.0, 0.0, 1.0])
      expect(described_class.new.to_a).to eq([0.0, 0.0, 0.0, 1.0])
      expect(described_class.new(1, 2, 3, 4).to_a).to eq([1.0, 2.0, 3.0, 4.0])
      expect(described_class.new([1, 2, 3, 4]).to_a).to eq([1.0, 2.0, 3.0, 4.0])
      expect(described_class.new(described_class[1, 2, 3, 4]).to_a).to eq([1.0, 2.0, 3.0, 4.0])
      expect(described_class.from_xyzw(1, 2, 3, 4).to_a).to eq([1.0, 2.0, 3.0, 4.0])
      expect(described_class[1, 2, 3, 4].to_xyzw).to eq([1.0, 2.0, 3.0, 4.0])
    end

    it "reads and writes components and indexes" do
      q = described_class.new(0, 0, 0, 1)
      expect(q.w).to eq(1.0)
      q.x = 1
      q[1] = 2
      q.z = 3
      q.w = 4
      expect(q.to_a).to eq([1.0, 2.0, 3.0, 4.0])
      expect(q[-1]).to eq(4.0)
      expect { q[4] }.to raise_error(IndexError)
    end

    it "validates inputs" do
      expect { described_class.new([1, 2, 3]) }.to raise_error(ArgumentError)
      expect { described_class.new("a") }.to raise_error(TypeError)
      expect { described_class.from_axis_angle(CGLM::Vec3[0, 0, 1], "a") }.to raise_error(TypeError)
    end
  end

  describe "rotation" do
    it "rotates vectors with *, rotate and rotate!" do
      expect_vec(z90 * CGLM::Vec3[1, 0, 0], [0, 1, 0])
      expect_vec(z90.rotate(CGLM::Vec3[1, 0, 0]), [0, 1, 0])
      v = CGLM::Vec3[1, 0, 0]
      expect(z90.rotate!(v)).to equal(v)
      expect_vec(v, [0, 1, 0])
      expect_vec(z90.rotate_vector(CGLM::Vec3[0, 1, 0]), [-1, 0, 0])
    end

    it "multiplies quaternions in order" do
      x90 = described_class.from_axis_angle(CGLM::Vec3[1, 0, 0], Math::PI / 2)
      combined = z90 * x90
      expect_vec(combined * CGLM::Vec3[0, 1, 0], z90.rotate(x90.rotate(CGLM::Vec3[0, 1, 0])))
      expect((z90 * identity).to_a).to eq(z90.to_a)
    end

    it "constructs from Euler angles in radians, and optionally degrees" do
      q = described_class.from_euler(0, Math::PI / 2, 0)
      expect_vec(q * CGLM::Vec3[0, 0, 1], [1, 0, 0])
      q_deg = described_class.from_euler(0, 90, 0, true)
      expect(q_deg.same_rotation?(q, 1e-5)).to be(true)
      expect(described_class.from_euler(0, 90, 0, degrees: true).same_rotation?(q, 1e-5)).to be(true)
      expect(described_class.from_euler(CGLM::Vec3[0, 90, 0], degrees: true).same_rotation?(q, 1e-5)).to be(true)
      expect(described_class.from_euler(CGLM::Vec3[0, Math::PI / 2, 0]).same_rotation?(q, 1e-5)).to be(true)
      expect_vec(q_deg.to_euler, [0, Math::PI / 2, 0], tolerance: 1e-4)
      expect { described_class.from_euler(1, 2) }.to raise_error(ArgumentError)
    end

    it "round-trips Euler angles for small angles" do
      q = described_class.from_euler(0.3, -0.4, 0.5)
      e = q.to_euler
      q2 = described_class.from_euler(e.x, e.y, e.z)
      expect(q2.same_rotation?(q, 1e-4)).to be(true)
    end
  end

  describe "quaternion math" do
    it "computes conjugate, inverse, dot and length" do
      q = described_class.new(1, 2, 3, 4)
      expect(q.conjugate.to_a).to eq([-1.0, -2.0, -3.0, 4.0])
      expect(q.conjugate.conjugate.to_a).to eq(q.to_a)
      expect_vec(q.normalize * q.inverse.normalize * CGLM::Vec3[1, 0, 0], [1, 0, 0])

      copy = q.dup
      copy.conjugate!
      expect(copy.to_a).to eq([-1.0, -2.0, -3.0, 4.0])
      copy = q.dup
      copy.invert!
      expect(copy.to_a).to eq(q.inverse.to_a)

      expect(q.length).to be_within(1e-5).of(Math.sqrt(30.0))
      expect(q.length_squared).to be_within(1e-5).of(30.0)
      expect(q.dot(q)).to be_within(1e-5).of(30.0)
      expect(q.dot(identity)).to be_within(1e-5).of(4.0)
    end

    it "normalizes out of place and in place" do
      q = described_class.new(1, 2, 3, 4)
      n = q.normalize
      expect(n.length).to be_within(1e-5).of(1.0)
      copy = q.dup
      expect(copy.normalize!).to equal(copy)
      expect(copy.length).to be_within(1e-5).of(1.0)
      expect_vec(copy, n.to_a)
    end

    it "interpolates with slerp and lerp" do
      q = described_class.from_axis_angle(CGLM::Vec3[0, 0, 1], Math::PI / 2)
      half = identity.slerp(q, 0.5)
      expect_vec(half * CGLM::Vec3[1, 0, 0], [Math.cos(Math::PI / 4), Math.sin(Math::PI / 4), 0])
      expect(identity.slerp(q, 0).same_rotation?(identity, 1e-5)).to be(true)
      expect(identity.slerp(q, 1).same_rotation?(q, 1e-5)).to be(true)
      expect(identity.lerp(q, 0.5).normalize.same_rotation?(half, 1e-4)).to be(true)
      expect(identity.nlerp(q, 0.5).same_rotation?(half, 1e-4)).to be(true)
    end

    it "converts to and from matrices and builds a basis" do
      q = described_class.from_axis_angle(CGLM::Vec3[0, 0, 1], Math::PI / 2)
      m4 = q.to_mat4
      expect_vec(m4.transform_direction(CGLM::Vec3[1, 0, 0]), [0, 1, 0])
      m3 = q.to_mat3
      expect_vec(m3 * CGLM::Vec3[1, 0, 0], [0, 1, 0])
      expect(described_class.from_mat4(m4).same_rotation?(q, 1e-3)).to be(true)
      expect(described_class.from_mat3(m3).same_rotation?(q, 1e-3)).to be(true)

      x_axis, y_axis, z_axis = q.basis
      expect_vec(x_axis, [0, 1, 0])
      expect_vec(y_axis, [-1, 0, 0])
      expect_vec(z_axis, [0, 0, 1])
      rebuilt = described_class.from_basis(x_axis, y_axis, z_axis)
      expect(rebuilt.same_rotation?(q, 1e-4)).to be(true)
    end

    it "compares rotations regardless of sign" do
      negated = described_class.new(-z90.x, -z90.y, -z90.z, -z90.w)
      expect(z90.same_rotation?(z90)).to be(true)
      expect(z90.same_rotation?(negated)).to be(true)
      expect(z90.same_rotation?(identity)).to be(false)
      expect(z90.same_rotation?(described_class.from_axis_angle(CGLM::Vec3[0, 0, 1], Math::PI / 2 + 0.1), 1e-4)).to be(false)
    end
  end

  describe "comparison and serialization" do
    it "compares, hashes and duplicates" do
      expect(described_class[0, 0, 0, 1]).to eq(identity)
      expect(described_class[0, 0, 0, 1].hash).to eq(identity.hash)
      expect(identity).not_to eq(z90)
      expect(identity.inspect).to include("CGLM::Quat")

      copy = identity.dup
      copy.x = 1
      expect(identity.x).to eq(0.0)
    end

    it "exposes raw float32 bytes and writes into buffers" do
      expect(identity.to_bytes.bytesize).to eq(16)
      expect(identity.to_bytes.unpack("F*")).to eq([0.0, 0.0, 0.0, 1.0])
      buffer = "\0" * 20
      identity.write_into(buffer, 4)
      expect(buffer[4, 16].unpack("F*")).to eq([0.0, 0.0, 0.0, 1.0])
      expect { identity.write_into("\0" * 8) }.to raise_error(IndexError)
    end

    it "rejects incompatible operands" do
      expect { identity * 2 }.to raise_error(TypeError)
      expect { identity * CGLM::Vec2[1, 2] }.to raise_error(TypeError)
    end
  end
end
