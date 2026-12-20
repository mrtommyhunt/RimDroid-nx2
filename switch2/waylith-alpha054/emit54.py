# SPDX-License-Identifier: GPL-3.0-or-later
def assembly(n):
    assert 8<=n<=32
    label=f'Rd54Shuffle{n}'
    ops=['.pushsection .text.rd54,"ax",%progbits','.p2align 2','.global '+label,'.type '+label+',%function',label+':','ldr x16,[x0,#32]','add x11,x0,#32']
    ops += [f'mov x{i},x{i+1}' for i in range(7)]
    ops += ['ldr x7,[sp]']
    for i in range(8,n):
        ops += [f'ldr x9,[sp,#{8*(i-7)}]',f'str x9,[sp,#{8*(i-8)}]']
    ops += ['br x16','.size '+label+',.-'+label,'.popsection']
    return '\n'.join(ops)
def declarations():
    return ''.join(f'extern "C" void Rd54Shuffle{n}();\n__asm__(R"rd54(\n{assembly(n)}\n)rd54");\n' for n in range(8,33))
if __name__=='__main__':
    print('#include <stdint.h>\n#include <assert.h>')
    for n in range(8,33):
        args=','.join(f'uint64_t a{i}' for i in range(n))
        vals=','.join(f'{100+i}ULL' for i in range(n))
        print('__asm__("'+assembly(n).replace('"','\\"').replace('\n','\\n')+'");')
        print(f'extern uint64_t Rd54Shuffle{n}(void*,{args});')
        print(f'static uint64_t target{n}({args})'+'{')
        for i in range(n):print(f'assert(a{i}=={100+i});')
        print(f'return {n};'+'}')
        print(f'static void test{n}(void)'+'{void* d[5]={0};'+f'd[4]=(void*)target{n}; assert(Rd54Shuffle{n}(d,{vals})=={n});'+'}')
    print('int main(void){'+''.join(f'test{n}();' for n in range(8,33))+'return 0;}')
