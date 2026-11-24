import ifj26.*

@main def main(): Unit =
  val s = "Scala"
  val len = strLength(s)
  val part = subStr(s, 1, 4)
  val code = ord("A", 0)
  val ch = chr(66)
  val d = 7.9
  val truncated = toInt(d)
  val truncStr = toStr(truncated)
  print(len)
  print(":")
  print(part)
  print(":")
  print(code)
  print(":")
  print(ch)
  print(":")
  print(truncStr)
