#!/system/bin/sh
# Print the slab caches that matter for the AF_UNIX skb reclaim geometry.
# slabinfo columns: name active_objs num_objs objsize objperslab pagesperslab
head -3 /proc/slabinfo
for n in kmalloc-1k kmalloc-2k kmalloc-4k kmalloc-8k kmalloc-16k mm_struct skbuff_head_cache; do
    grep "^$n " /proc/slabinfo
done