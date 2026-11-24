import ifj26.*

@main def main(): Unit =
  val x = 3
  val y = 3.5
  val a = 2
  val b = 2.0
  if x < y then
    print("lt")
  else
    print("ge")
  print("|")
  if a == b then
    print("eq")
  else
    print("ne")
