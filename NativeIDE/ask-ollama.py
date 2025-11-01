import requests

prompt = "Write a Python program that asks the user for a number and prints the sum of that number and 10"

try:
    response = requests.post('http://localhost:11434/api/generate', 
        json={"model": "codellama:7b", "prompt": prompt, "stream": False}, 
        timeout=30)
    
    result = response.json()
    print("Ollama says:")
    print(result.get('response', 'No response'))
    
except Exception as e:
    print(f"Error: {e}")
    print("\nFallback solution:")
    print("num = int(input('Enter a number: '))")
    print("print(f'Sum: {num + 10}')")