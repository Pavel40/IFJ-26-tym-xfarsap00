import ifj26.*

@main def main(): Unit =
  val x = 0
  val same = x == 0 && x != 1
  print(toStr(same))
  print("|")
  if x < 0 then
    print("negative")
  else if x == 0 then
    print("zero")
