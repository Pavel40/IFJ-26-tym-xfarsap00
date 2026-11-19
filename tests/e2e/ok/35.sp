import ifj26.*

@main def main(): Unit =
  val input = readBoolean()
  val result = !input || input && false
  print(toStr(result))
