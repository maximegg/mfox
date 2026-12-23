; Hand-written: checks the link with the runtime and exit code 101.
@.file = private unnamed_addr constant [10 x i8] c"main.mfox\00"
@.message = private unnamed_addr constant [33 x i8] c"index 5 out of bounds (length 3)\00"

declare void @mfox_panic(ptr, i64, i64, ptr) noreturn

define i32 @main() {
  call void @mfox_panic(ptr @.file, i64 66, i64 18, ptr @.message)
  unreachable
}
