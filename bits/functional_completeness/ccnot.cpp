consteval auto ccnot(bool a, bool b, bool c){
   return c ^ (a & b ? 1 : 0);
}

consteval auto cnot(bool a){
    return ccnot(1,1,a);
}

consteval auto cand(bool a, bool b){
    return ccnot(a,b,0);
}

consteval auto nand(bool a, bool b){
    return cnot(cand(a,b));
}

consteval auto cor(bool a, bool b){
    return ccnot(cnot(a),cnot(b), 1);
}

consteval auto cxor1(bool a, bool b){
    return cnot(cor(ccnot(a,b,0), ccnot(cnot(a),cnot(b),0)));
}

consteval auto cxor2(bool a, bool b){
    return ccnot(1, b, a); 
}

int main(){
    static_assert(ccnot(1,1,0) & ccnot(1,0,1));
    static_assert(!cnot(1) & cnot(0));  
    static_assert(cand(1,1) & !cand(0,0) & !cand(0,1) & !cand(1,0));
    static_assert(cor(1,0) & cor(0,1) & cor(1,1) && !cor(0,0));
    static_assert(cxor1(1,0) & cxor1(0,1) & !cxor1(0,0) & !cxor1(1,1));
    static_assert(cxor2(1,0) & cxor2(0,1) & !cxor2(0,0) & !cxor2(1,1));
}
