FROM python:3.12
WORKDIR /app
COPY requirements.txt .
RUN pip install -r requirements.txt 
COPY . .
RUN make module PYTHON=python
CMD ["python", "driver.py", "rsi", "--database", "data/data.db"]