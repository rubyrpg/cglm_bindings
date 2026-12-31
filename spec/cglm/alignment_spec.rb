# frozen_string_literal: true

RSpec.describe "CGLM value storage" do
  it "works regardless of where Ruby places the TypedData payload" do
    200.times do |i|
      # Vary heap churn so the allocator hands out differently aligned slots.
      Array.new(i % 17) { Object.new }

      vec = CGLM::Vec4[1.0, 2.0, 3.0, 4.0]
      mat = CGLM::Mat4.translation(1.0, 2.0, 3.0)
      quat = CGLM::Quat.from_axis_angle(CGLM::Vec3[0.0, 0.0, 1.0], Math::PI / 2)

      expect(vec.dot(vec)).to be_within(1e-5).of(30.0)
      expect(mat.transform_point(CGLM::Vec3[0.0, 0.0, 0.0]).to_a).to eq([1.0, 2.0, 3.0])
      expect((quat * CGLM::Vec3[1.0, 0.0, 0.0]).to_a[1]).to be_within(1e-5).of(1.0)
    end
  end
end
