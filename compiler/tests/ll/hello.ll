; Hand-written: checks the .ll -> clang -> executable chain (step 0).
@.hello = private unnamed_addr constant [17 x i8] c"Hello from mfox\0A\00"

declare i32 @printf(ptr, ...)

define i32 @main() {
  %n = call i32 (ptr, ...) @printf(ptr @.hello)
  ret i32 0
}
