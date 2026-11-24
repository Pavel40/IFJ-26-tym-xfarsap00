import ifj26.*

def marker(): Boolean =
  print("X")
  true

@main def main(): Unit =
  val a = false && marker()
  val b = true || marker()
  print(toStr(a))
  print("|")
  print(toStr(b))
