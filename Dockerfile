FROM alpine:3.19

RUN apk add --no-cache gcc musl-dev

WORKDIR /app

COPY server.c index.html style.css script.js ./

RUN gcc -O2 -Wall -o server server.c

EXPOSE 8080

CMD ["./server"]
