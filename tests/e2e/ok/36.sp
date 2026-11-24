import ifj26.*

def both(a: Boolean, b: Boolean): Boolean = a && b

@main def main(): Unit =
  val x = both(true, 5 > 3)
  val y = both(true, false)
  print(toStr(x))
  print("|")
  print(toStr(y))
