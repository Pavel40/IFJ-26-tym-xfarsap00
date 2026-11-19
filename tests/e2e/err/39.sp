import ifj26.*

def bad(): Int =
  return "a"

@main def main(): Unit = 
  val r = bad()
  print(r)
