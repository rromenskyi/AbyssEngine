add_executable(ring_buffer_test ./RingBufferTest.c ../src/common/RingBuffer.c ../src/util/Mutex.c)
target_link_libraries(ring_buffer_test)
target_compile_definitions(ring_buffer_test PRIVATE NO_LOGGING)

add_test(NAME ring_buffer_test COMMAND $<TARGET_FILE:ring_buffer_test>)

add_executable(hero_save_test ./HeroSaveTest.c ../src/common/HeroSave.c)
target_compile_definitions(hero_save_test PRIVATE NO_LOGGING)

add_test(NAME hero_save_test COMMAND $<TARGET_FILE:hero_save_test>)
