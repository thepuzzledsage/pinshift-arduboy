#pragma once
#include <stdint.h>
#include <math.h>

namespace pinshift {
enum Rebound : uint8_t { Soft, Classic, Spring };

// Runner's own motion. Units are pixels, seconds and one runner mass.
// During contact, positive velocity is into the face.
struct Physics {
  static constexpr uint8_t substeps = 4;
  static constexpr float hz = 60 * substeps;
  static constexpr float dt = 1.0f / hz;             // seconds per integration step
  static constexpr float initialVelocity = 45.0f;    // px/s, once on room or lab reset
  static constexpr float mass = 1.0f;                // runner inertia
  static constexpr float area = 4.0f;                // contact area, px^2
  static constexpr float restVolume = 24.0f;         // trapped gas when round, px^3
  static constexpr float ambient = 300.0f;           // outside and initial pressure, force/px^2
  static constexpr float damping = 0.0f;             // contact loss, mass/s
  static constexpr float padForce = 16.0f;           // force over the pad's seven cells

  static float stiffness(Rebound mode) {             // spring k, force/px
    return mode == Soft ? 320.0f : (mode == Classic ? 1200.0f : 3200.0f);
  }

  float velocity = 0;       // signed px/s
  float compression = 0;    // inward displacement, px

  float springForce(Rebound mode) const { return -stiffness(mode) * compression; }
  float volume() const { return restVolume - area * compression; }
  float pressure() const { return ambient * restVolume / volume(); }
  float gasForce() const { return -(pressure() - ambient) * area; }

  // Integrate the mean velocity over the step. Without a pad, no force
  // acts along the rail and velocity is left untouched.
  float travel(bool powered) {
    const float before = velocity;
    if (powered) velocity += (padForce / mass) * dt;
    return (before + velocity) / (2 * hz);
  }

  // x denotes compression; the volume is A*(L-x). Use positive magnitudes
  // here and subtract the resulting impulse once, in the direction of contact.
  static constexpr float L = restVolume / area;
  static constexpr float C = ambient * area;
  // Average restoring force from the change in stored work over [a,b].
  // Spring: k*(a+b)/2. Gas: C*(L*log((L-a)/(L-b))/(b-a)-1).
  // Evaluate the small difference using the even series of atanh(r)/r.
  static float average(float a,float b,float k) {
    const float mid=(a+b)*0.5f;
    const float inv=1.0f/(L-mid);
    const float r=(b-a)*0.5f*inv;
    const float z=r*r;
    float gas;
    if(z<0.02f) {
      const float t=z*(1.0f/3+z*(1.0f/5+z*(1.0f/7)));
      gas=(mid+L*t)*inv;
    } else gas=L*logf((L-a)/(L-b))/(b-a)-1.0f;
    return k*mid+C*gas;
  }

  // Average velocity advances position. Work per displacement supplies force.
  // Solve only for the end position; never replace v with an energy target.
  float impact(Rebound mode) {
    const float h=dt;
    const float a=compression,k=stiffness(mode),h2=h*h/(2*mass);
    const float freeEnd=a+h*velocity;
    // At a zero endpoint the residual tells us which side contains the root.
    float b=freeEnd-h2*(k*a+C*a/(L-a));
    if(velocity<0 && b<=0) {
      const float boundary=average(a,0,k);
      if(freeEnd<=h2*boundary) {
        // No time split. U is identically zero in free space. Spread the
        // work from a back to zero over the full displacement, including
        // the portion in free space. Solve the midpoint displacement
        // equation for distance, then apply that mean force for all h.
        const float work=a*boundary;
        const float drift=-h*velocity;
        const float distance=0.5f*(drift+sqrtf(drift*drift+4*h2*work));
        const float mean=work/distance;
        velocity-=h*mean/mass;
        compression=0;
        return distance-a;
      }
    }
    // The residual is monotone on [0,L). Newton's derivative is the
    // difference between endpoint and mean force divided by displacement.
    float lo=0,hi=L;
    // In a very deep squeeze the local force can put that first guess
    // outside the domain. Seed Newton with the force linearized at a.
    // No force evaluation is allowed at V<=0, even for rejected trials.
    if(!(b>lo && b<hi)){
      const float g=L-a;
      const float derivative=0.5f*(k+C*L/(g*g));
      b=a+(b-a)/(1+h2*derivative);
      if(!(b>lo && b<hi))b=0.5f*(a+L);
      if(!(b<L))b=a;
    }
    float f=0;
    for(uint8_t i=0;i<10;++i) {
      f=average(a,b,k);
      const float error=(b-freeEnd)+h2*f;
      if(fabsf(error)<=0.00000048f)break;
      if(error>0)hi=b;else lo=b;
      const float d=b-a;
      const float slope=fabsf(d)>0.001f ?
        (k*b+C*b/(L-b)-f)/d : 0.5f*(k+C*L/((L-a)*(L-a)));
      float q=b-error/(1+h2*slope);
      if(q==b)break;
      if(!(q>lo && q<hi)){
        // When an inward Newton trial would cross the singularity, shrink
        // the remaining volume geometrically inside the bracket.
        q=hi==L ? lo+0.875f*(hi-lo) : (lo+hi)*0.5f;
      }
      if(!(q>lo && q<hi))break;
      if(i==9)break;
      b=q;
    }
    velocity-=h*f/mass;
    compression=b;
    return 0;
  }
};
} // namespace pinshift
