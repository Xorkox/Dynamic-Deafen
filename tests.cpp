#include "src/RunState.hpp"
#include <cassert>
int main(){ RunState r; r.begin(0,false,70,10); assert(!r.reached(69.9f)&&r.reached(70)); r.begin(20,true,70,10); assert(!r.reached(29.9f)&&r.reached(30)); r.begin(50,true,70,10); assert(r.reached(60)); r.begin(95,true,70,10); assert(!r.reached(100)); r.begin(90,true,70,10); assert(r.reached(100)); r.stop(); assert(!r.reached(100)); }
