#pragma once
#include "./body.hpp"
#include <PK/Core/set.hpp>
#include <PK/Math/transform.hpp>

namespace pk {
    class Joint {
        public:
            enum class Form { 
                spring, weld, rope 
            }; 

            struct Attachment {
                BodyID bodyID; 
                vec3 pos{0.f};
            };

            Form type;

            Attachment A, B;

            union {
                struct { f32 stiffness, length; }; // spring, rope
                //struct { f32 maxangle; };          // angular
            };

            quat rel{1, 0, 0, 0}, rot0{1, 0, 0, 0};

            quat relRot{1.f, 0.f, 0.f, 0.f};
            quat rotA{1.f, 0.f, 0.f, 0.f};

            vec3 hingeAxes[2] = {vec3{0}, vec3{0}};

            static Joint makeWeld() noexcept {
                return {
                    .type = Form::weld
                };
            }

            static Joint makeSpring(f32 stiffness, f32 length) noexcept {
                return {
                    .type = Form::spring,
                    .stiffness = stiffness,
                    .length = length
                };
            }

            static Joint makeRope(f32 length) noexcept {
                return {
                    .type = Form::rope,
                    .length = length
                };
            }

            Joint& attach0(BodyHandle &Body, vec3 pos) noexcept {
                A = {.bodyID = Body.getID(), .pos = pos};
                
                rotA = Body.t;
                return *this;
            }

            Joint& attach1(BodyHandle &Body, vec3 pos) noexcept {
                B = {.bodyID = Body.getID(), .pos = pos};
        
                if (type == Form::weld)
                    relRot = conjugate(rotA) * Body.t.rot;
                
                return *this;
            }
    };

    using JointHandle = handle<Joint>;
    using JointID     = SID<Joint>;
}