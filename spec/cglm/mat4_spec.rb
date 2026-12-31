# frozen_string_literal: true

RSpec.describe CGLM::Mat4 do
  # Mathematical rows: [[1..4], [5..8], [9..12], [13..16]] in column-major order.
  let(:m) do
    described_class[
      1, 5, 9, 13,
      2, 6, 10, 14,
      3, 7, 11, 15,
      4, 8, 12, 16
    ]
  end
  let(:identity_flat) do
    [1.0, 0.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 0.0, 1.0]
  end

  describe "construction and access" do
    it "defaults to identity and supports columns, flat values and copies" do
      expect(described_class.new.to_a).to eq(identity_flat)
      expect(described_class.identity.to_a).to eq(identity_flat)
      expect(described_class.zero.to_a).to eq(Array.new(16, 0.0))
      expect(m.to_a).to eq([
        1.0, 5.0, 9.0, 13.0,
        2.0, 6.0, 10.0, 14.0,
        3.0, 7.0, 11.0, 15.0,
        4.0, 8.0, 12.0, 16.0
      ])
      expect(m.to_columns).to eq([
        [1.0, 5.0, 9.0, 13.0],
        [2.0, 6.0, 10.0, 14.0],
        [3.0, 7.0, 11.0, 15.0],
        [4.0, 8.0, 12.0, 16.0]
      ])
      columns = m.to_columns
      expect(described_class.new(columns).to_a).to eq(m.to_a)
      expect(described_class[columns[0], columns[1], columns[2], columns[3]].to_a).to eq(m.to_a)
      expect(described_class.new(m).to_a).to eq(m.to_a)
    end

    it "indexes by column then row, matching OpenGL/CGLM" do
      expect(m[0, 0]).to eq(1.0)
      expect(m[0, 1]).to eq(5.0)
      expect(m[1, 0]).to eq(2.0)
      expect(m[3, 2]).to eq(12.0)
      m[3, 2] = 99
      expect(m[3, 2]).to eq(99.0)
      expect { m[4, 0] }.to raise_error(IndexError)
      expect { m[0, 4] }.to raise_error(IndexError)
    end

    it "exposes raw column-major float32 data" do
      expect(m.to_a).to eq([
        1.0, 5.0, 9.0, 13.0,
        2.0, 6.0, 10.0, 14.0,
        3.0, 7.0, 11.0, 15.0,
        4.0, 8.0, 12.0, 16.0
      ])
      expect(m.to_bytes.bytesize).to eq(64)
      expect(m.to_bytes.unpack("F*")).to eq(m.to_a)
    end
  end

  describe "factory methods" do
    it "builds translation and scaling matrices" do
      expect_mat(described_class.translation(1, 2, 3).to_a, [
        1, 0, 0, 0,
        0, 1, 0, 0,
        0, 0, 1, 0,
        1, 2, 3, 1
      ])
      expect_mat(described_class.translation(CGLM::Vec3[1, 2, 3]).to_a, described_class.translation(1, 2, 3).to_a)
      expect_mat(described_class.scaling(2, 3, 4).to_a, [
        2, 0, 0, 0,
        0, 3, 0, 0,
        0, 0, 4, 0,
        0, 0, 0, 1
      ])
      expect_mat(described_class.scaling(2).to_a, [
        2, 0, 0, 0,
        0, 2, 0, 0,
        0, 0, 2, 0,
        0, 0, 0, 1
      ])
      expect_mat(described_class.scaling(CGLM::Vec3[2, 3, 4]).to_a, described_class.scaling(2, 3, 4).to_a)
    end

    it "builds rotation matrices" do
      expect_vec(described_class.rotation_z(Math::PI / 2).transform_direction(CGLM::Vec3[1, 0, 0]), [0, 1, 0])
      expect_vec(described_class.rotation_x(Math::PI / 2).transform_direction(CGLM::Vec3[0, 1, 0]), [0, 0, 1])
      expect_vec(described_class.rotation_y(Math::PI / 2).transform_direction(CGLM::Vec3[0, 0, 1]), [1, 0, 0])
      expect_vec(described_class.rotation(CGLM::Vec3[0, 0, 1], Math::PI / 2).transform_direction(CGLM::Vec3[1, 0, 0]), [0, 1, 0])
    end

    it "builds a look-at view matrix" do
      view = described_class.look_at(CGLM::Vec3[0, 0, 5], CGLM::Vec3[0, 0, 0], CGLM::Vec3[0, 1, 0])
      expect_vec(view.transform_point(CGLM::Vec3[0, 0, 5]), [0, 0, 0])
      expect_vec(view.transform_point(CGLM::Vec3[0, 0, 0]), [0, 0, -5])
      expect_vec(view.transform_point(CGLM::Vec3[1, 1, 5]), [1, 1, 0])
    end

    it "builds perspective and orthographic projection matrices" do
      fovy = Math::PI / 3
      aspect = 1.5
      near = 1.0
      far = 11.0
      perspective = described_class.perspective(fovy, aspect, near, far)
      f = 1.0 / Math.tan(fovy / 2.0)
      expect(perspective[0, 0]).to be_within(1e-5).of(f / aspect)
      expect(perspective[1, 1]).to be_within(1e-5).of(f)
      expect(perspective[2, 2]).to be_within(1e-5).of(-(far + near) / (far - near))
      expect(perspective[3, 2]).to be_within(1e-5).of(-(2 * far * near) / (far - near))
      expect(perspective[2, 3]).to be_within(1e-5).of(-1.0)
      expect(perspective[3, 3]).to be_within(1e-5).of(0.0)

      ortho = described_class.ortho(-4, 4, -3, 3, 0.5, 100.5)
      expect(ortho[0, 0]).to be_within(1e-5).of(2.0 / 8.0)
      expect(ortho[1, 1]).to be_within(1e-5).of(2.0 / 6.0)
      expect(ortho[2, 2]).to be_within(1e-5).of(-2.0 / 100.0)
      expect(ortho[3, 3]).to be_within(1e-5).of(1.0)
      expect(described_class.orthographic(-4, 4, -3, 3, 0.5, 100.5).to_a).to eq(ortho.to_a)
    end

    it "builds a rotation matrix from a quaternion" do
      q = CGLM::Quat.from_axis_angle(CGLM::Vec3[0, 0, 1], Math::PI / 2)
      expect_vec(described_class.from_quat(q).transform_direction(CGLM::Vec3[1, 0, 0]), [0, 1, 0])
      expect(described_class.identity.to_quat.same_rotation?(CGLM::Quat.identity)).to be(true)
    end
  end

  describe "operations" do
    it "multiplies matrices and vectors" do
      expect((m * m).to_a).to eq([
        90.0, 202.0, 314.0, 426.0,
        100.0, 228.0, 356.0, 484.0,
        110.0, 254.0, 398.0, 542.0,
        120.0, 280.0, 440.0, 600.0
      ])

      v = CGLM::Vec4[1, 2, 3, 1]
      expect_vec(m * v, [18.0, 46.0, 74.0, 102.0])
      expect_vec(m.transform_vec4(v), [18.0, 46.0, 74.0, 102.0])
    end

    it "writes products into a supplied matrix and supports in-place multiply" do
      t = described_class.translation(1, 2, 3)
      out = described_class.zero
      result = described_class.multiply(t, t, out)
      expect(result).to equal(out)
      expect_vec(out.transform_point(CGLM::Vec3[0, 0, 0]), [2, 4, 6])
      expect(t.dup.multiply!(t).to_a).to eq(out.to_a)
    end

    it "transforms points, directions and bulk points" do
      translation = described_class.translation(1, 2, 3)
      expect_vec(translation.transform_point(CGLM::Vec3[1, 1, 1]), [2, 3, 4])
      expect_vec(translation.transform_direction(CGLM::Vec3[1, 1, 1]), [1, 1, 1])
      points = [CGLM::Vec3[0, 0, 0], CGLM::Vec3[1, 0, 0], CGLM::Vec3[0, 1, 0]]
      expect(translation.transform_points(points).map(&:to_a)).to eq([[1.0, 2.0, 3.0], [2.0, 2.0, 3.0], [1.0, 3.0, 3.0]])
      expect(points.map(&:to_a)).to eq([[0.0, 0.0, 0.0], [1.0, 0.0, 0.0], [0.0, 1.0, 0.0]])
      expect(translation.transform_points!(points)).to equal(points)
      expect(points.map(&:to_a)).to eq([[1.0, 2.0, 3.0], [2.0, 2.0, 3.0], [1.0, 3.0, 3.0]])
      expect { translation.transform_points([CGLM::Vec2[1, 2]]) }.to raise_error(TypeError)
    end

    it "transposes, inverts and computes the determinant" do
      t = described_class.translation(1, 2, 3)
      expect_mat((t.transpose.inverse * t.transpose).to_a, identity_flat)
      expect(t.determinant).to be_within(1e-5).of(1.0)
      expect_vec((t.inverse * t).transform_point(CGLM::Vec3[4, 5, 6]), [4, 5, 6])
      copy = described_class.new(t)
      copy.invert!
      expect_mat(copy.to_a, t.inverse.to_a)

      transposed = described_class.new(m)
      transposed.transpose!
      expect(transposed).to eq(m.transpose)
    end

    it "compares, hashes, duplicates and writes into buffers" do
      expect(described_class.new(m)).to eq(m)
      expect(described_class.new(m).hash).to eq(m.hash)
      expect(m).not_to eq(described_class.identity)
      expect(m.inspect).to include("CGLM::Mat4")

      copy = m.dup
      copy[0, 0] = 99
      expect(m[0, 0]).to eq(1.0)

      buffer = "\0" * 68
      m.write_into(buffer, 4)
      expect(buffer[4, 64].unpack("F*")).to eq(m.to_a)
      expect { m.write_into("\0" * 32) }.to raise_error(IndexError)
    end

    it "rejects bad operand types and bad arrays" do
      expect { m * CGLM::Vec3[1, 2, 3] }.to raise_error(TypeError)
      expect { m * 2 }.to raise_error(TypeError)
      expect { described_class.new([1, 2, 3]) }.to raise_error(ArgumentError)
      expect { described_class.new([[1, 2], [3, 4], [5, 6]]) }.to raise_error(ArgumentError)
    end
  end
end
