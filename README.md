# P6 Content Delivery Network (CDN)

## Approach
We implemented a simple DNS server that can redirect users from the given domain to already known replica servers
that host http caches.

#### DNS Server - Python
- Created a simple DNS server that responds DNS requests to the specified domain with an A record to a replica server
- The replica server the DNS responds with is the closest replica server to the requester
  - Uses geoip api to get the locations of the replica server and requesters (and caches it)
  - measured using the Haversine formula for great-circle distance

#### HTTP Server - Python / C
- HTTP cache uses python's http.server as the HTTP interface
- HTTP server caches HTTP content using custom Python extension built in C using the Python/C API
  - Cached HTTP content as files in a directory
  - Cache state stored on disk using mmap
  - Implements LRU caching policy

#### Scripts
- Created bash scripts to deploy / run / stop servers
- Script runs commands as background process to decrease execution time
- Executes server code using the screen command to make debugging easier

## Challenges
- One of the challenges was figuring out exactly which fields needed to be implemented for a dns packet, since the library was a bit confusing.
- Another challenge was figuring out why our Geo-Ip was directing clients to weird locations, such as Georgia to Japan. It turned out that we weren't taking into account
how the globe worked with coordinates, and had to switch to a more complicated method.
- A big challenge was figuring out how to use the Python-C api, since our caching uses a custom C module in our http server. 
- One error that was tricky to resolve was realizing that our Geo-Ip api was erroring over https since it wanted http
- The stop bash script was causing issues when it tried to kill other students programs with pkill

## Work Distribution
- Robert Gwertzman -> DNS Server, HTTP Server Interface
- Kyle Moy -> HTTP Cache, Geo-IP Distance Formula, Bash Scripts, Tests
