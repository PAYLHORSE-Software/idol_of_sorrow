# ___________________________________
# idol of sorrow: math routines
# 
# https://number-none.com/product/Understanding%20Slerp%2C%20Then%20Not%20Using%20It/
# https://zeux.io/2016/05/05/optimizing-slerp/
# 
.section .rodata
.balign 16
EULER_SINCOS:
.float  2.605107738e-6
.float -0.0001980901725
.float  0.008333049715
.float -0.1666665822
.float  2.315241727e-5
.float -0.001385362935
.float  0.04166357219
.float -0.4999990463
.float  0.5
.float  0.0
.float  0.0
.float  0.0

.text
.set noreorder  # "don't fuck with my shit"

.balign 16
.globl hs_align
.type hs_align, @function  # mark ELF symbol as STT_FUNC
hs_align:
        
        lqc2 $vf1, 0($4)
        lqc2 $vf2, 0($5)
        
        vmul.xyzw $vf3, $vf1, $vf2
        vaddy.x $vf3, $vf3, $vf3y
        vaddw.z $vf3, $vf3, $vf3w
        vaddz.x $vf3, $vf3, $vf3z
        
        qmfc2.ni $2, $vf3  # GPR <-- VF, no interlock
        srl $2, $2, 31

        beq $2, $0, 1f
        vsub.xyzw $vf2, $vf0, $vf0

        vsub.xyzw $vf1, $vf2, $vf1
        sqc2 $vf1, 0($4)
        
        1:

        jr $31
        nop
.size hs_align, . - hs_align

.balign 16
.globl euler_to_quat
.type euler_to_quat, @function
euler_to_quat:

.macro quat_product
        vmul.xyzw   $vf1, $vf1, $vf23
        vmul.xyzw   $vf2, $vf2, $vf23
        vmul.xyzw   $vf3, $vf3, $vf24
        vmul.xyzw   $vf4, $vf4, $vf24
        vmul.xyzw   $vf5, $vf5, $vf25
        vmul.xyzw   $vf6, $vf6, $vf25
.endm

.macro quat_add lane
        vadd\lane\().xyzw $vf1, $vf1, $vf26\lane
        vadd\lane\().xyzw $vf2, $vf2, $vf27\lane
        vadd\lane\().xyzw $vf3, $vf3, $vf26\lane
        vadd\lane\().xyzw $vf4, $vf4, $vf27\lane
        vadd\lane\().xyzw $vf5, $vf5, $vf26\lane
        vadd\lane\().xyzw $vf6, $vf6, $vf27\lane
.endm

.macro quat_transpose dest, lane
        vadd\lane\().x \dest, $vf15, $vf11\lane
        vadd\lane\().y \dest, $vf15, $vf12\lane
        vadd\lane\().z \dest, $vf15, $vf13\lane
        vadd\lane\().w \dest, $vf15, $vf14\lane
.endm
        
        lui $5, %hi(EULER_SINCOS)
        addiu $5, $5, %lo(EULER_SINCOS)
        
        lqc2 $vf28, 0x20($5)
        lqc2 $vf20, 0x10($4)
        lqc2 $vf21, 0x40($4)
        lqc2 $vf22, 0x70($4)
        lqc2 $vf26, 0($5)
        
        vmulx.xyzw $vf20, $vf20, $vf28x
        vmulx.xyzw $vf21, $vf21, $vf28x
        vmulx.xyzw $vf22, $vf22, $vf28x
        
        lqc2 $vf27, 0x10($5)
        
        vmul.xyzw $vf23, $vf20, $vf20
        vmul.xyzw $vf24, $vf21, $vf21
        vmul.xyzw $vf25, $vf22, $vf22
        
        vsub.xyzw $vf15, $vf0, $vf0
        
        vmulx.xyzw $vf1, $vf23, $vf26x
        vmulx.xyzw $vf2, $vf23, $vf27x
        vmulx.xyzw $vf3, $vf24, $vf26x
        vmulx.xyzw $vf4, $vf24, $vf27x
        vmulx.xyzw $vf5, $vf25, $vf26x
        vmulx.xyzw $vf6, $vf25, $vf27x
        
        # Horner method
        quat_add y
        quat_product
        quat_add z
        quat_product
        quat_add w
        quat_product
        
        vaddw.xyzw $vf1, $vf1, $vf0w
        vaddw.xyzw $vf2, $vf2, $vf0w
        vaddw.xyzw $vf3, $vf3, $vf0w
        vaddw.xyzw $vf4, $vf4, $vf0w
        vaddw.xyzw $vf5, $vf5, $vf0w
        vaddw.xyzw $vf6, $vf6, $vf0w
        
        vmul.xyzw $vf1, $vf1, $vf20
        vmul.xyzw $vf3, $vf3, $vf21
        vmul.xyzw $vf5, $vf5, $vf22
        
        vmul.xyzw $vf7,  $vf4, $vf6
        vmul.xyzw $vf10, $vf3, $vf6
        vnop
        vmul.xyzw $vf8,  $vf3, $vf5
        vmul.xyzw $vf9,  $vf4, $vf5
        
        vmula.xyzw ACC, $vf7, $vf1
        vnop
        vmadd.xyzw $vf11, $vf8, $vf2
        
        vmula.xyzw ACC, $vf9, $vf1
        vmadd.xyzw $vf12, $vf10, $vf2
        
        vmula.xyzw ACC, $vf9, $vf2
        vmsub.xyzw $vf13, $vf10, $vf1
        
        vmula.xyzw ACC, $vf7, $vf2
        vmsub.xyzw $vf14, $vf8, $vf1
        
        quat_transpose $vf16, x
        quat_transpose $vf17, y
        quat_transpose $vf18, z
        quat_transpose $vf19, w
        
        sqc2 $vf16, 0x10($4)
        sqc2 $vf17, 0x40($4)
        sqc2 $vf18, 0x70($4)
        sqc2 $vf19, 0xA0($4)
        
        jr $31
        nop
.size euler_to_quat, . - euler_to_quat

.balign 16
.globl lerp_model_matrix
.type lerp_model_matrix, @function
lerp_model_matrix:
        
        mfc1 $2, $12
        qmtc2.ni $2, $vf18
        vsubx.w $vf19, $vf0, $vf18x
        
        lqc2 $vf16, 0x10($5)
        lqc2 $vf17, 0x10($6)
        vmulax.xyzw ACC, $vf17, $vf18x
        vmaddw.xyzw $vf16, $vf16, $vf19w
        lqc2 $vf22, 0x00($5)
        lqc2 $vf23, 0x00($6)
        vmul.xyzw $vf20, $vf16, $vf16
        lqc2 $vf24, 0x20($5)
        lqc2 $vf25, 0x20($6)
        vaddy.x $vf20, $vf20, $vf20y
        vaddw.z $vf20, $vf20, $vf20w
        vaddz.x $vf20, $vf20, $vf20z
        vrsqrt Q, $vf0w, $vf20x
        
        # ^^ vrsqrt
        vmulax.xyz ACC, $vf23, $vf18x
        vmaddw.xyz $vf22, $vf22, $vf19w
        vmulax.xyz ACC, $vf25, $vf18x
        vmaddw.xyz $vf24, $vf24, $vf19w
        vmove.w $vf22, $vf0
        vaddw.xyz $vf26, $vf0, $vf0w
        sqc2 $vf22, 0x30($4)
        vsub.w $vf22, $vf0, $vf0
        vsub.w $vf23, $vf0, $vf0
        vsub.w $vf25, $vf0, $vf0
        vwaitq
        
        vmulq.xyzw $vf16, $vf16, Q
        vadd.xyz $vf17, $vf16, $vf16
        vmul.xyz $vf27, $vf16, $vf17
        
        vopmula.xyz ACC, $vf16, $vf17
        vmaddw.xyz $vf29, $vf17, $vf16w
        vmsubw.xyz $vf30, $vf17, $vf16w
        
        vaddy.x $vf28, $vf27, $vf27y
        vaddz.y $vf28, $vf27, $vf27z
        vaddx.z $vf28, $vf27, $vf27x
        vsub.xyz $vf28, $vf26, $vf28
        
        vaddz.y $vf22, $vf0, $vf29z
        vaddy.z $vf22, $vf0, $vf30y
        
        vaddz.x $vf23, $vf0, $vf30z
        vaddx.z $vf23, $vf0, $vf29x
        
        vaddy.x $vf25, $vf0, $vf29y
        vaddx.y $vf25, $vf0, $vf30x
        
        vaddy.x $vf22, $vf0, $vf28y
        vaddz.y $vf23, $vf0, $vf28z
        vaddx.z $vf25, $vf0, $vf28x
        
        vmulx.xyz $vf22, $vf22, $vf24x
        vmuly.xyz $vf23, $vf23, $vf24y
        vmulz.xyz $vf25, $vf25, $vf24z
        
        sqc2 $vf22, 0($4)
        sqc2 $vf23, 0x10($4)
        sqc2 $vf25, 0x20($4)
        
        jr $31
        nop
.size lerp_model_matrix, . - lerp_model_matrix
